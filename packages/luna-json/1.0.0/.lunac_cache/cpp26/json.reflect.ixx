export module json.reflect;
import luna.std.win11;
import json.value;

export namespace json::reflect {

namespace detail {

template <typename T>
struct Wrapper {
    T value;
};

template <typename T>
inline const Wrapper<T> kAnchor{};

template <auto Ptr>
consteval std::string_view raw_member_signature() noexcept {
    return __PRETTY_FUNCTION__;
}

consteval std::string_view extract_member_name(std::string_view sig) noexcept {
    // Clang format: `... [Ptr = &kAnchor.value.<field_name>]`
    std::size_t rb = sig.size();
    while (rb > 0 && sig[rb - 1] != ']') --rb;
    if (rb > 0) --rb;
    std::size_t dot = rb;
    while (dot > 0 && sig[dot - 1] != '.' && sig[dot - 1] != ':') --dot;
    return std::string_view(sig.data() + dot, rb - dot);
}

template <typename T>
struct is_vector_t { static constexpr bool value = false; };
template <typename U>
struct is_vector_t<std::vector<U>> { static constexpr bool value = true; using elem = U; };

template <typename T>
struct is_optional_t { static constexpr bool value = false; };
template <typename U>
struct is_optional_t<std::optional<U>> { static constexpr bool value = true; using elem = U; };

} // namespace detail

/**
 * @brief Количество полей агрегатной структуры T на этапе компиляции (C++26 P1061).
 */
template <typename T>
consteval std::size_t field_count() noexcept {
    const auto& [...fields] = detail::kAnchor<T>.value;
    return sizeof...(fields);
}

/**
 * @brief Имя I-го поля структуры T на этапе компиляции (C++26 P1061 + P2662 pack indexing).
 */
template <typename T, std::size_t I>
consteval std::string_view field_name() noexcept {
    const auto& [...fields] = detail::kAnchor<T>.value;
    return detail::extract_member_name(detail::raw_member_signature<&fields...[I]>());
}

template <typename T, std::size_t I>
inline constexpr std::string_view kFieldName = field_name<T, I>();

/**
 * @brief Обходит все поля структуры `obj` на этапе компиляции без макросов и накладных расходов.
 * @param obj Экземпляр агрегатной структуры
 * @param fn Колбэк `(std::string_view name, auto&& field_ref)`
 */
template <typename T, typename Fn>
inline void for_each_field(T&& obj, Fn&& fn) {
    using CleanT = luna::remove_cvref_t<T>;
    auto&& [...fields] = obj;
    [&]<std::size_t... Is>(luna::index_sequence<Is...>) {
        (fn(kFieldName<CleanT, Is>, fields...[Is]), ...);
    }(luna::make_index_sequence<sizeof...(fields)>{});
}

} // namespace json::reflect

export namespace json {

/**
 * @brief Автоматическая рефлексивная сериализация любого типа T в `json::Value`.
 */
template <typename T>
[[nodiscard]] Value to_value(const T& val) {
    using U = luna::remove_cvref_t<T>;
    if constexpr (luna::is_same_v<U, Value>) {
        return val;
    } else if constexpr (luna::is_same_v<U, bool>) {
        return Value(val);
    } else if constexpr (luna::integral<U>) {
        return Value(static_cast<std::i64>(val));
    } else if constexpr (luna::floating_point<U>) {
        return Value(static_cast<double>(val));
    } else if constexpr (luna::is_same_v<U, std::string> || luna::is_same_v<U, std::string_view>) {
        return Value(val);
    } else if constexpr (reflect::detail::is_vector_t<U>::value) {
        Value arr = Value::make_array();
        for (const auto& elem : val) {
            arr.push_back(to_value(elem));
        }
        return arr;
    } else if constexpr (reflect::detail::is_optional_t<U>::value) {
        if (!val.has_value()) return Value(nullptr);
        return to_value(*val);
    } else {
        Value obj = Value::make_object();
        reflect::for_each_field(val, [&](std::string_view name, const auto& field) {
            obj.set(name, to_value(field));
        });
        return obj;
    }
}

/**
 * @brief Автоматическая рефлексивная сериализация любого типа T в JSON-строку.
 */
template <typename T>
[[nodiscard]] std::string to_json(const T& val, int indent = 0) {
    return stringify(to_value(val), indent);
}

/**
 * @brief Автоматическая рефлексивная десериализация `json::Value` в тип T.
 */
template <typename T>
[[nodiscard]] std::expected<T, Error> from_value(const Value& v) {
    using U = luna::remove_cvref_t<T>;
    if constexpr (luna::is_same_v<U, Value>) {
        return v;
    } else if constexpr (luna::is_same_v<U, bool>) {
        if (!v.is_bool()) return std::unexpected<Error>(Error{"Expected boolean", 0, 0});
        return v.as_bool();
    } else if constexpr (luna::integral<U>) {
        if (!v.is_number()) return std::unexpected<Error>(Error{"Expected integer number", 0, 0});
        return static_cast<U>(v.as_int());
    } else if constexpr (luna::floating_point<U>) {
        if (!v.is_number()) return std::unexpected<Error>(Error{"Expected floating-point number", 0, 0});
        return static_cast<U>(v.as_number());
    } else if constexpr (luna::is_same_v<U, std::string>) {
        if (!v.is_string()) return std::unexpected<Error>(Error{"Expected string", 0, 0});
        return v.as_string();
    } else if constexpr (reflect::detail::is_vector_t<U>::value) {
        if (!v.is_array()) return std::unexpected<Error>(Error{"Expected array", 0, 0});
        using Elem = typename reflect::detail::is_vector_t<U>::elem;
        U out;
        for (const auto& item : v.as_array()) {
            auto parsed = from_value<Elem>(item);
            if (!parsed) return std::unexpected<Error>(parsed.error());
            out.push_back(std::move(*parsed));
        }
        return out;
    } else if constexpr (reflect::detail::is_optional_t<U>::value) {
        if (v.is_null()) return U{};
        using Elem = typename reflect::detail::is_optional_t<U>::elem;
        auto parsed = from_value<Elem>(v);
        if (!parsed) return std::unexpected<Error>(parsed.error());
        return U(std::move(*parsed));
    } else {
        if (!v.is_object()) return std::unexpected<Error>(Error{"Expected JSON object", 0, 0});
        U out{};
        std::optional<Error> first_err;
        reflect::for_each_field(out, [&](std::string_view name, auto& field) {
            if (first_err.has_value()) return;
            using FieldT = luna::remove_cvref_t<decltype(field)>;
            const Value* fv = v.find(name);
            if (!fv) {
                if constexpr (!reflect::detail::is_optional_t<FieldT>::value) {
                    first_err = Error{std::format("Missing required field '{}'", name), 0, 0};
                }
                return;
            }
            auto parsed = from_value<FieldT>(*fv);
            if (!parsed) {
                first_err = Error{std::format("Field '{}': {}", name, parsed.error().message), 0, 0};
                return;
            }
            field = std::move(*parsed);
        });
        if (first_err.has_value()) return std::unexpected<Error>(*first_err);
        return out;
    }
}

/**
 * @brief Парсит JSON-строку и сразу десериализует её в структуру T через рефлексию.
 */
template <typename T>
[[nodiscard]] std::expected<T, Error> from_json(std::string_view text) {
    auto dom = parse(text);
    if (!dom) return std::unexpected<Error>(dom.error());
    return from_value<T>(*dom);
}

} // namespace json
