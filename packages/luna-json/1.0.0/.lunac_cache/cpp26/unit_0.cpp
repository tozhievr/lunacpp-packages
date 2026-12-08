#line 1 "bench\\bench.cpp"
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

static std::i64 now_ns() noexcept {
    return luna::win11::system_clock::now().time_since_epoch().count();
}

int main() {
    User sample{
        .name = "Roman",
        .age = 21,
        .active = true,
        .rating = 9.75,
        .roles = {"compiler", "stdlib", "lpm", "linter"},
        .nickname = std::string("tozhievr"),
        .address = Address{.city = "Moscow", .zip = 101000}
    };

    std::string payload = json::to_json(sample, 0);
    constexpr int kIters = 10000;

    // 1. DOM parse benchmark
    std::size_t sink = 0;
    std::i64 t0 = now_ns();
    for (int i = 0; i < kIters; ++i) {
        auto r = json::parse(payload);
        if (r) sink += r->as_object().size();
    }
    std::i64 t1 = now_ns();
    double parse_ms = static_cast<double>(t1 - t0) / 1e6;
    double parse_ops = (static_cast<double>(kIters) * 1000.0) / (parse_ms > 0.001 ? parse_ms : 0.001);
    double parse_mb_s = (static_cast<double>(kIters * payload.size()) / (1024.0 * 1024.0)) / ((parse_ms > 0.001 ? parse_ms : 0.001) / 1000.0);

    // 2. Reflection to_json benchmark
    std::i64 t2 = now_ns();
    for (int i = 0; i < kIters; ++i) {
        auto s = json::to_json(sample, 0);
        sink += s.size();
    }
    std::i64 t3 = now_ns();
    double ser_ms = static_cast<double>(t3 - t2) / 1e6;
    double ser_ops = (static_cast<double>(kIters) * 1000.0) / (ser_ms > 0.001 ? ser_ms : 0.001);

    // 3. Reflection from_json benchmark
    std::i64 t4 = now_ns();
    for (int i = 0; i < kIters; ++i) {
        auto u = json::from_json<User>(payload);
        if (u) sink += u->roles.size();
    }
    std::i64 t5 = now_ns();
    double deser_ms = static_cast<double>(t5 - t4) / 1e6;
    double deser_ops = (static_cast<double>(kIters) * 1000.0) / (deser_ms > 0.001 ? deser_ms : 0.001);

    std::println("luna-json@1.0.0 Benchmark ({} iterations, payload={} B, sink={}):", (kIters), (payload.size()), (sink));
    std::println("  json::parse()            : {} ms | {} ops/s | {} MB/s", (parse_ms), (parse_ops), (parse_mb_s));
    std::println("  json::to_json<User>()    : {} ms | {} ops/s", (ser_ms), (ser_ops));
    std::println("  json::from_json<User>()  : {} ms | {} ops/s", (deser_ms), (deser_ops));
    return 0;
}
