#ifndef ETF_H
#define ETF_H

#include <iostream>
#include <map>
#include <string>

#include <istream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <algorithm>
#include <vector>
#include <string>
#include <charconv>
#include <istream>


namespace {

            double parse_or_zero(std::string_view token) {
                if (token.empty() || token == "--") {
                    return 0.0;
                }
                if (token.front() == '+') {
                    token.remove_prefix(1);
                }
                double val = 0.0;
                const char* begin = token.data();
                const char* end = begin + token.size();
                auto [ptr, ec] = std::from_chars(begin, end, val);
                return (ec == std::errc{} && ptr == end) ? val : 0.0;
            }

} // namespace

struct etf {
    std::string yymmdd;       // 日期，例如 "20261208"
    std::string code;         // 代码，例如 "SH510500"
    std::string name;         // 名称
    double pct_chg = 0.0;     // 涨幅%
    double price = 0.0;       // 现价
    double change = 0.0;      // 涨跌
    double total_share = 0.0; // 总股本；非数字或缺失时为 0.0

    friend std::istream& operator>>(std::istream& is, etf& record) {
        record.pct_chg = 0.0;
        record.price = 0.0;
        record.change = 0.0;
        record.total_share = 0.0;

        std::string pct_token, price_token, change_token, share_token;
        if (is >> record.code >> record.name >> pct_token >> price_token >> change_token >> share_token) {
            record.pct_chg = parse_or_zero(pct_token);
            record.price = parse_or_zero(price_token);
            record.change = parse_or_zero(change_token);
            record.total_share = parse_or_zero(share_token);
        }
        return is;
    }
};


struct etfs {
    std::map<std::string, std::vector<etf>> items;

    // 插入一条记录到 code 对应的 vector 中：
    // 若 record.yymmdd 非空且已存在同日记录，overwrite=true 覆盖，overwrite=false 跳过；
    // 否则追加到末尾。
    bool insert(const std::string& code, const etf& record, bool overwrite = true) {
        auto& vec = items[code];
        if (!record.yymmdd.empty()) {
            auto it = std::find_if(vec.begin(), vec.end(), [&](const etf& item) {
                return item.yymmdd == record.yymmdd;
            });
            if (it != vec.end()) {
                if (!overwrite) {
                    return false;
                }
                *it = record;
                return true;
            }
        }
        vec.push_back(record);
        return true;
    }

    // 1. 查询某只代码的所有历史记录列表
    const std::vector<etf>* find(const std::string& code) const {
        auto it = items.find(code);
        if (it == items.end()) {
            return nullptr;
        }
        return &(it->second);
    }

    std::vector<etf>* find(const std::string& code) {
        auto it = items.find(code);
        if (it == items.end()) {
            return nullptr;
        }
        return &(it->second);
    }

    // 2. 查询某只代码在指定日期的记录
    const etf* find(const std::string& code, const std::string& yymmdd) const {
        const auto* vec = find(code);
        if (!vec) {
            return nullptr;
        }
        for (const auto& item : *vec) {
            if (item.yymmdd == yymmdd) {
                return &item;
            }
        }
        return nullptr;
    }

    etf* find(const std::string& code, const std::string& yymmdd) {
        auto* vec = find(code);
        if (!vec) {
            return nullptr;
        }
        for (auto& item : *vec) {
            if (item.yymmdd == yymmdd) {
                return &item;
            }
        }
        return nullptr;
    }
};


void files_to_etfs(const std::vector<std::string>& files_to_process, etfs& pool) ;
#endif // ETF_H

// int main() {
//     etfs pool;

//     etf r1;
//     r1.yymmdd = "20261208";
//     r1.code = "SH510500";
//     r1.name = "中证500ETF南方";
//     r1.price = 6.475;

//     etf r2 = r1;
//     r2.yymmdd = "20261209";
//     r2.price = 6.559;

//     pool.insert(r1.code, r1);
//     pool.insert(r2.code, r2);

//     // 查全部日期记录
//     if (const auto* hist = pool.find("SH510500")) {
//         std::cout << "共有 " << hist->size() << " 条记录\n";
//     }

//     // 查指定日期记录
//     if (const etf* day_rec = pool.find("SH510500", "20261209")) {
//         std::cout << day_rec->yymmdd << " 现价: " << day_rec->price << "\n";
//     }

//     return 0;
// }