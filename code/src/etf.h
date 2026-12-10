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

struct etf {
    std::string code;                   // 代码，例如 "SH510500"
    std::string name;                   // 名称
    double pct_chg = 0.0;               // 涨幅%
    double price = 0.0;                 // 现价
    double change = 0.0;                // 涨跌
    std::optional<double> total_share;  // 总股本；"--" 时为 std::nullopt

    friend std::istream& operator>>(std::istream& is, etf& record) {
        std::string share_token;
        if (is >> record.code >> record.name >> record.pct_chg >> record.price >> record.change) {
            if (is >> share_token) {
                if (share_token == "--") {
                    record.total_share = std::nullopt;
                } else {
                    try {
                        record.total_share = std::stod(share_token);
                    } catch (...) {
                        record.total_share = std::nullopt;
                    }
                }
            } else {
                record.total_share = std::nullopt;
            }
        }
        return is;
    }
};

struct etfs {
    std::map<std::string, etf> items;

    bool insert(const std::string& code, const etf& record, bool overwrite = true) {
        if (!overwrite && items.find(code) != items.end()) {
            return false;
        }
        items[code] = record;
        return true;
    }

    const etf* find(const std::string& code) const {
        auto it = items.find(code);
        if (it == items.end()) {
            return nullptr;
        }
        return &(it->second);
    }

    etf* find(const std::string& code) {
        auto it = items.find(code);
        if (it == items.end()) {
            return nullptr;
        }
        return &(it->second);
    }
};


// int main() {
//     // 模拟一行去掉“代码”列后的行情数据：名称 涨幅% 现价 涨跌 总股本
//     std::istringstream iss1("中证500ETF南方 -1.28 6.475 -0.084 14578169000");
//     etf r1;
//     r1.yymmdd = "261209";
//     if (iss1 >> r1) {
//         std::cout << r1.name << " " << r1.price << " " << r1.total_share.value_or(-1.0) << "\n";
//     }

//     // 总股本为 "--" 的行
//     std::istringstream iss2("红利低波 -0.23 11329.1497 -26.1859 --");
//     etf r2;
//     r2.yymmdd = "261209";
//     if (iss2 >> r2) {
//         std::cout << r2.name << " has_share=" << r2.total_share.has_value() << "\n";
//     }

//     return 0;
// }


void files_to_etfs(const std::vector<std::string>& files_to_process);
#endif // ETF_H