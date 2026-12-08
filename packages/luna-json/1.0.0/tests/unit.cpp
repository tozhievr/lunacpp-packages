import luna.std.win11;
import json.value;
import json.reflect;

struct Address {
    std::string city;
    int zip;
};

struct User {
    std::string name;
    int age;
    bool active;
    double rating;
    std::vector<std::string> roles;
    std::optional<std::string> nickname;
    Address address;
};

// Compile-time reflection invariants
static_assert(json::reflect::field_count<Address>() == 2);
static_assert(json::reflect::field_name<Address, 0>() == "city");
static_assert(json::reflect::field_name<Address, 1>() == "zip");
static_assert(json::reflect::field_count<User>() == 7);
static_assert(json::reflect::field_name<User, 0>() == "name");
static_assert(json::reflect::field_name<User, 6>() == "address");

static bool test_reflection_roundtrip() {
    User orig{
        .name = "Roman",
        .age = 21,
        .active = true,
        .rating = 9.75,
        .roles = {"compiler", "stdlib", "lpm"},
        .nickname = std::string("tozhievr"),
        .address = Address{.city = "Moscow", .zip = 101000}
    };

    std::string pretty = json::to_json(orig, 2);
    auto parsed = json::from_json<User>(pretty);
    if (!parsed) {
        std::println("[FAIL] reflection roundtrip: {parsed.error().message}");
        return false;
    }
    const User& u = *parsed;
    if (u.name != orig.name || u.age != orig.age || u.active != orig.active) return false;
    if (u.roles.size() != 3 || u.roles[0] != "compiler" || u.roles[2] != "lpm") return false;
    if (!u.nickname.has_value() || *u.nickname != "tozhievr") return false;
    if (u.address.city != "Moscow" || u.address.zip != 101000) return false;

    // Compact serialization round-trip with empty optional
    User minimal{
        .name = "Guest",
        .age = 0,
        .active = false,
        .rating = 0.0,
        .roles = {},
        .nickname = luna::nullopt,
        .address = Address{.city = "", .zip = 0}
    };
    auto compact = json::to_json(minimal, 0);
    auto parsed2 = json::from_json<User>(compact);
    if (!parsed2) return false;
    if (parsed2->nickname.has_value()) return false;
    if (!parsed2->roles.empty()) return false;
    return true;
}

static bool test_dom_edge_cases() {
    // Empty object & array
    auto empty_obj = json::parse("{}");
    auto empty_arr = json::parse("[]");
    if (!empty_obj || !empty_obj->is_object() || !empty_obj->as_object().empty()) return false;
    if (!empty_arr || !empty_arr->is_array() || !empty_arr->as_array().empty()) return false;

    // Escapes, negative numbers, scientific notation, null, booleans
    auto dom = json::parse(R"({"msg":"line1\n\t\"quoted\"\\end","neg":-42,"sci":1.5e2,"t":true,"f":false,"n":null})");
    if (!dom) return false;
    if (dom->find("msg")->as_string() != "line1\n\t\"quoted\"\\end") return false;
    if (dom->find("neg")->as_int() != -42) return false;
    if (dom->find("sci")->as_int() != 150) return false;
    if (!dom->find("t")->as_bool() || dom->find("f")->as_bool()) return false;
    if (!dom->find("n")->is_null()) return false;
    return true;
}

static bool test_error_handling() {
    auto e1 = json::parse("");
    if (e1.has_value()) return false;

    auto e2 = json::parse("{\n  \"broken\": [1, 2, ]\n}");
    if (e2.has_value()) return false;
    if (e2.error().line != 2) return false;

    auto e3 = json::parse("\"unterminated");
    if (e3.has_value()) return false;

    auto e4 = json::from_json<Address>(R"({"city": 123, "zip": "bad"})");
    if (e4.has_value()) return false;
    return true;
}

int main() {
    int failed = 0;
    if (!test_reflection_roundtrip()) { std::println("[FAIL] test_reflection_roundtrip"); ++failed; }
    else { std::println("[PASS] test_reflection_roundtrip"); }

    if (!test_dom_edge_cases()) { std::println("[FAIL] test_dom_edge_cases"); ++failed; }
    else { std::println("[PASS] test_dom_edge_cases"); }

    if (!test_error_handling()) { std::println("[FAIL] test_error_handling"); ++failed; }
    else { std::println("[PASS] test_error_handling"); }

    if (failed == 0) {
        std::println("luna-json@1.0.0 unit tests: ALL PASS (3/3 suites)");
    }
    return failed;
}
