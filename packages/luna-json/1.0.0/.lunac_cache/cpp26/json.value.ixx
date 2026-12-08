export module json.value;
import luna.std.win11;

export namespace json {

/**
 * @brief Тип значения JSON DOM (RFC 8259).
 */
enum class Kind : std::u8 {
    Null = 0,
    Bool,
    Number,
    String,
    Array,
    Object,
};

/**
 * @brief Ошибка парсинга или десериализации JSON с точной позицией.
 */
struct Error {
    std::string message;
    std::size_t line = 1;
    std::size_t col  = 1;
};

/**
 * @brief Универсальное значение JSON DOM (NPABI, без сторонних заголовков).
 */
class Value {
public:
    using Array  = std::vector<Value>;
    using Member = std::pair<std::string, Value>;
    using Object = std::vector<Member>;

private:
    Kind        kind_{Kind::Null};
    bool        bool_val_{false};
    double      num_val_{0.0};
    std::string str_val_{};
    Array       arr_val_{};
    Object      obj_val_{};

public:
    Value() noexcept = default;
    Value(decltype(nullptr)) noexcept : kind_(Kind::Null) {}
    Value(bool b) noexcept : kind_(Kind::Bool), bool_val_(b) {}
    Value(int n) noexcept : kind_(Kind::Number), num_val_(static_cast<double>(n)) {}
    Value(std::i64 n) noexcept : kind_(Kind::Number), num_val_(static_cast<double>(n)) {}
    Value(std::u64 n) noexcept : kind_(Kind::Number), num_val_(static_cast<double>(n)) {}
    Value(float n) noexcept : kind_(Kind::Number), num_val_(static_cast<double>(n)) {}
    Value(double n) noexcept : kind_(Kind::Number), num_val_(n) {}
    Value(const char* s) : kind_(Kind::String), str_val_(s ? s : "") {}
    Value(std::string_view sv) : kind_(Kind::String), str_val_(sv) {}
    Value(const std::string& s) : kind_(Kind::String), str_val_(s) {}
    Value(std::string&& s) noexcept : kind_(Kind::String), str_val_(std::move(s)) {}
    Value(Array arr) noexcept : kind_(Kind::Array), arr_val_(std::move(arr)) {}
    Value(Object obj) noexcept : kind_(Kind::Object), obj_val_(std::move(obj)) {}

    [[nodiscard]] static Value make_array() noexcept { Value v; v.kind_ = Kind::Array; return v; }
    [[nodiscard]] static Value make_object() noexcept { Value v; v.kind_ = Kind::Object; return v; }

    [[nodiscard]] Kind kind() const noexcept { return kind_; }
    [[nodiscard]] bool is_null() const noexcept { return kind_ == Kind::Null; }
    [[nodiscard]] bool is_bool() const noexcept { return kind_ == Kind::Bool; }
    [[nodiscard]] bool is_number() const noexcept { return kind_ == Kind::Number; }
    [[nodiscard]] bool is_string() const noexcept { return kind_ == Kind::String; }
    [[nodiscard]] bool is_array() const noexcept { return kind_ == Kind::Array; }
    [[nodiscard]] bool is_object() const noexcept { return kind_ == Kind::Object; }

    [[nodiscard]] bool as_bool() const noexcept { return bool_val_; }
    [[nodiscard]] double as_number() const noexcept { return num_val_; }
    [[nodiscard]] std::i64 as_int() const noexcept { return static_cast<std::i64>(num_val_); }
    [[nodiscard]] const std::string& as_string() const noexcept { return str_val_; }
    [[nodiscard]] Array& as_array() noexcept { return arr_val_; }
    [[nodiscard]] const Array& as_array() const noexcept { return arr_val_; }
    [[nodiscard]] Object& as_object() noexcept { return obj_val_; }
    [[nodiscard]] const Object& as_object() const noexcept { return obj_val_; }

    void push_back(Value v) {
        if (kind_ != Kind::Array) kind_ = Kind::Array;
        arr_val_.push_back(std::move(v));
    }

    void set(std::string_view key, Value val) {
        if (kind_ != Kind::Object) kind_ = Kind::Object;
        for (auto& [k, v] : obj_val_) {
            if (k == key) { v = std::move(val); return; }
        }
        obj_val_.push_back(std::make_pair(std::string(key), std::move(val)));
    }

    [[nodiscard]] const Value* find(std::string_view key) const noexcept {
        if (kind_ != Kind::Object) return nullptr;
        for (const auto& [k, v] : obj_val_) {
            if (k == key) return &v;
        }
        return nullptr;
    }

    [[nodiscard]] bool contains(std::string_view key) const noexcept {
        return find(key) != nullptr;
    }

    [[nodiscard]] Value& operator[](std::size_t idx) { return arr_val_[idx]; }
    [[nodiscard]] const Value& operator[](std::size_t idx) const { return arr_val_[idx]; }
};

namespace detail {

inline void append_escaped_string(std::string& out, std::string_view s) {
    out.push_back('"');
    for (std::size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    static constexpr char hex[] = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(hex[(c >> 4) & 0xF]);
                    out.push_back(hex[c & 0xF]);
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

inline void append_indent(std::string& out, int spaces) {
    for (int i = 0; i < spaces; ++i) out.push_back(' ');
}

inline void stringify_impl(const Value& v, std::string& out, int indent, int depth) {
    switch (v.kind()) {
        case Kind::Null:
            out += "null";
            break;
        case Kind::Bool:
            out += v.as_bool() ? "true" : "false";
            break;
        case Kind::Number: {
            double d = v.as_number();
            std::i64 iv = static_cast<std::i64>(d);
            if (static_cast<double>(iv) == d) {
                out += std::format("{}", iv);
            } else {
                out += std::format("{}", d);
            }
            break;
        }
        case Kind::String:
            append_escaped_string(out, v.as_string().view());
            break;
        case Kind::Array: {
            const auto& arr = v.as_array();
            if (arr.empty()) { out += "[]"; break; }
            out.push_back('[');
            if (indent > 0) out.push_back('\n');
            for (std::size_t i = 0; i < arr.size(); ++i) {
                if (indent > 0) append_indent(out, (depth + 1) * indent);
                stringify_impl(arr[i], out, indent, depth + 1);
                if (i + 1 < arr.size()) out.push_back(',');
                if (indent > 0) out.push_back('\n');
            }
            if (indent > 0) append_indent(out, depth * indent);
            out.push_back(']');
            break;
        }
        case Kind::Object: {
            const auto& obj = v.as_object();
            if (obj.empty()) { out += "{}"; break; }
            out.push_back('{');
            if (indent > 0) out.push_back('\n');
            for (std::size_t i = 0; i < obj.size(); ++i) {
                if (indent > 0) append_indent(out, (depth + 1) * indent);
                append_escaped_string(out, obj[i].first.view());
                out += (indent > 0) ? ": " : ":";
                stringify_impl(obj[i].second, out, indent, depth + 1);
                if (i + 1 < obj.size()) out.push_back(',');
                if (indent > 0) out.push_back('\n');
            }
            if (indent > 0) append_indent(out, depth * indent);
            out.push_back('}');
            break;
        }
    }
}

class Parser {
    std::string_view src_;
    std::size_t pos_{0};
    std::size_t line_{1};
    std::size_t col_{1};

    [[nodiscard]] bool eof() const noexcept { return pos_ >= src_.size(); }
    [[nodiscard]] char peek() const noexcept { return eof() ? '\0' : src_[pos_]; }

    char advance() noexcept {
        char c = src_[pos_++];
        if (c == '\n') { ++line_; col_ = 1; }
        else { ++col_; }
        return c;
    }

    void skip_ws() noexcept {
        while (!eof() && std::isspace(static_cast<unsigned char>(peek()))) advance();
    }

    [[nodiscard]] std::unexpected<Error> fail(std::string msg) const {
        return std::unexpected<Error>(Error{std::move(msg), line_, col_});
    }

    std::expected<std::string, Error> parse_string() {
        if (peek() != '"') return fail("Expected '\"'");
        advance();
        std::string out;
        while (!eof()) {
            char c = advance();
            if (c == '"') return out;
            if (c == '\\') {
                if (eof()) return fail("Unterminated escape sequence");
                char e = advance();
                switch (e) {
                    case '"':  out.push_back('"');  break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/');  break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    case 'u': {
                        if (pos_ + 4 > src_.size()) return fail("Incomplete \\uXXXX escape");
                        unsigned code = 0;
                        for (int k = 0; k < 4; ++k) {
                            char h = advance();
                            unsigned d = 0;
                            if (h >= '0' && h <= '9') d = static_cast<unsigned>(h - '0');
                            else if (h >= 'a' && h <= 'f') d = static_cast<unsigned>(10 + h - 'a');
                            else if (h >= 'A' && h <= 'F') d = static_cast<unsigned>(10 + h - 'A');
                            else return fail("Invalid hex digit in \\uXXXX");
                            code = (code << 4) | d;
                        }
                        if (code < 0x80) {
                            out.push_back(static_cast<char>(code));
                        } else if (code < 0x800) {
                            out.push_back(static_cast<char>(0xC0 | (code >> 6)));
                            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        } else {
                            out.push_back(static_cast<char>(0xE0 | (code >> 12)));
                            out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        }
                        break;
                    }
                    default:
                        return fail("Unknown escape character");
                }
            } else {
                out.push_back(c);
            }
        }
        return fail("Unterminated string literal");
    }

    std::expected<Value, Error> parse_number() {
        bool neg = false;
        if (peek() == '-') { neg = true; advance(); }
        if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) {
            return fail("Expected digit in number");
        }
        double val = 0.0;
        while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
            val = val * 10.0 + static_cast<double>(advance() - '0');
        }
        if (!eof() && peek() == '.') {
            advance();
            if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) {
                return fail("Expected digit after '.'");
            }
            double frac = 0.1;
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                val += static_cast<double>(advance() - '0') * frac;
                frac *= 0.1;
            }
        }
        if (!eof() && (peek() == 'e' || peek() == 'E')) {
            advance();
            bool exp_neg = false;
            if (!eof() && (peek() == '+' || peek() == '-')) {
                exp_neg = (advance() == '-');
            }
            if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) {
                return fail("Expected exponent digits");
            }
            int exp = 0;
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                exp = exp * 10 + (advance() - '0');
            }
            double scale = 1.0;
            for (int i = 0; i < exp; ++i) scale *= 10.0;
            val = exp_neg ? (val / scale) : (val * scale);
        }
        return Value(neg ? -val : val);
    }

    bool consume_literal(std::string_view lit) noexcept {
        if (pos_ + lit.size() > src_.size()) return false;
        for (std::size_t i = 0; i < lit.size(); ++i) {
            if (src_[pos_ + i] != lit[i]) return false;
        }
        for (std::size_t i = 0; i < lit.size(); ++i) advance();
        return true;
    }

    std::expected<Value, Error> parse_array() {
        advance(); // '['
        Value arr = Value::make_array();
        skip_ws();
        if (peek() == ']') { advance(); return arr; }
        for (;;) {
            skip_ws();
            auto elem = parse_value();
            if (!elem) return std::unexpected<Error>(elem.error());
            arr.push_back(std::move(*elem));
            skip_ws();
            if (peek() == ',') { advance(); continue; }
            if (peek() == ']') { advance(); return arr; }
            return fail("Expected ',' or ']' in array");
        }
    }

    std::expected<Value, Error> parse_object() {
        advance(); // '{'
        Value obj = Value::make_object();
        skip_ws();
        if (peek() == '}') { advance(); return obj; }
        for (;;) {
            skip_ws();
            auto key = parse_string();
            if (!key) return std::unexpected<Error>(key.error());
            skip_ws();
            if (peek() != ':') return fail("Expected ':' after object key");
            advance();
            skip_ws();
            auto val = parse_value();
            if (!val) return std::unexpected<Error>(val.error());
            obj.set(key->view(), std::move(*val));
            skip_ws();
            if (peek() == ',') { advance(); continue; }
            if (peek() == '}') { advance(); return obj; }
            return fail("Expected ',' or '}' in object");
        }
    }

public:
    explicit Parser(std::string_view s) noexcept : src_(s) {}

    std::expected<Value, Error> parse_value() {
        skip_ws();
        if (eof()) return fail("Unexpected end of JSON input");
        char c = peek();
        if (c == '"') {
            auto s = parse_string();
            if (!s) return std::unexpected<Error>(s.error());
            return Value(std::move(*s));
        }
        if (c == '[') return parse_array();
        if (c == '{') return parse_object();
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parse_number();
        if (c == 't' && consume_literal("true"))  return Value(true);
        if (c == 'f' && consume_literal("false")) return Value(false);
        if (c == 'n' && consume_literal("null"))  return Value(nullptr);
        return fail("Unexpected token in JSON");
    }

    std::expected<Value, Error> parse_root() {
        auto v = parse_value();
        if (!v) return v;
        skip_ws();
        if (!eof()) return fail("Trailing characters after JSON root");
        return v;
    }
};

} // namespace detail

/**
 * @brief Сериализует json::Value в строку (indent == 0 — компактно, indent > 0 — pretty-print).
 */
[[nodiscard]] inline std::string stringify(const Value& v, int indent = 0) {
    std::string out;
    detail::stringify_impl(v, out, indent, 0);
    return out;
}

/**
 * @brief Парсит JSON-строку по RFC 8259.
 * @return `std::expected<json::Value, json::Error>`
 */
[[nodiscard]] inline std::expected<Value, Error> parse(std::string_view text) {
    detail::Parser p(text);
    return p.parse_root();
}

} // namespace json
