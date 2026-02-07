#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <cstdint>
#include <algorithm>
#include <fstream>
#include <unordered_set>
#include <bit>

class RandomStreamGen {
public:
    RandomStreamGen(uint32_t seed = 1503) : rng(seed) {
        chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
        length = std::uniform_int_distribution<size_t>(1, 30);
        char_idx = std::uniform_int_distribution<size_t>(0, chars.size() - 1);
    }

    std::vector<std::string> next_part(size_t part_size) {
        std::vector<std::string> part;
        part.reserve(part_size);
        for (size_t i = 0; i < part_size; ++i) {
            part.push_back(generate_string());
        }
        return part;
    }

private:
    std::mt19937 rng;
    std::string chars;
    std::uniform_int_distribution<size_t> length;
    std::uniform_int_distribution<size_t> char_idx;

    std::string generate_string() {
        size_t len = length(rng);
        std::string res;
        res.reserve(len);
        for (size_t i = 0; i < len; ++i) {
            res.push_back(chars[char_idx(rng)]);
        }
        return res;
    }
};

class HashFuncGen {
public:
    static uint32_t hash(const std::string& key) {
        uint32_t P = 151;
        uint32_t h = 0;
        for (char c : key) {
            h = h * P + static_cast<uint8_t>(c);
        }
        h ^= h << 16;
        return h;
    }
};

class HyperLogLog {
public:
    HyperLogLog(int B) : b(B) {
        m = 1 << b;
        regs.assign(m, 0);
        double a;
        if (m == 16) a = 0.673;
        else if (m == 32) a = 0.697;
        else if (m == 64) a = 0.709;
        else a = 0.7213 / (1.0 + 1.079 / m);
        alpha = a * m * m;
    }

    void add(const std::string& item) {
        uint32_t x = HashFuncGen::hash(item);
        uint32_t j = x >> (32 - b);
        uint32_t w = x << b;
        uint8_t rank = get_rank(w);
        if (rank > regs[j]) {
            regs[j] = rank;
        }
    }

    double count() const {
        double sum = 0.0;
        for (int val : regs) {
            sum += std::pow(2.0, -val);
        }
        double e = alpha / sum;

        if (e <= 2.5 * m) {
            int v = 0;
            for (int val : regs) {
                if (val == 0) v++;
            }
            if (v > 0) {
                e = m * std::log(static_cast<double>(m) / v);
            }
        }
        return e;
    }

private:
    int b;
    int m;
    double alpha;
    std::vector<uint8_t> regs;

    uint8_t get_rank(uint32_t val) {
        if (val == 0) return 32 - b + 1;
        return std::countl_zero(val) + 1;
    }

};

class RealValue {
public:
    void add(const std::string& item) {
        um.insert(item);
    }

    size_t count() const {
        return um.size();
    }

private:
    std::unordered_set<std::string> um;
};


int main() {
    // Проверка B=10, 12, 14, 16
    // std::vector<int> bcand = {10, 12, 14, 16};
    // RandomStreamGen test_gen(42);
    // auto data = test_gen.next_part(20000);
    //
    // RealValue rv_test;
    // for(const auto& s : data) rv_test.add(s);
    // size_t true_count = rv_test.count();
    //
    // std::cout << "Реальное количество: " << true_count << std::endl;
    // for (int b : bcand) {
    //     HyperLogLog hll(b);
    //     for(const auto& s : data) hll.add(s);
    //     double est = hll.count();
    //     double err = std::abs(est - static_cast<double>(true_count)) / static_cast<double>(true_count) * 100.0;
    //     std::cout << "B=" << b << " (" << (1<<b) << " regs): E=" << (int)est
    //               << " Error=" << std::fixed << std::setprecision(2) << err << "%" << std::endl;
    // }


    // эксперимент
    const int nums = 20;
    const int count = 100000;
    const int part_size = 5000;
    const int b = 14;

    std::ofstream csv("hll_results.csv");
    csv << "run_id,step,count,hll_est\n";

    for (int run = 0; run < nums; ++run) {
        RandomStreamGen gen(1503 + run);
        HyperLogLog hll(b);
        RealValue real;

        for (int t = part_size; t <= count; t += part_size) {
            auto part = gen.next_part(part_size);
            for (const auto& item : part) {
                hll.add(item);
                real.add(item);
            }
            csv << run << ","
                << t << ","
                << real.count() << ","
                << std::fixed << std::setprecision(2) << hll.count() << "\n";
        }
    }

    csv.close();
    std::cout << "Эксперимент - ВСЕ" << "\n";

    return 0;
}