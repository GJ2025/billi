#include "common.h"
#include "etf.h"
#include "show.h"

bool has_etf(std::string_view name) {
    return name.find("ETF") != std::string_view::npos;
}

void read_etf_records(const std::string& filename, etfs& pool) {
    std::ifstream infile(filename);
    std::string line;

    std:: string yymmdd = extract_filename(filename);

    size_t line_no = 0;


    std::getline(infile, line);
    line_no++; 

    while (std::getline(infile, line)) {
         line_no++; 
        if (line.empty()) {
            continue;
        } 

        std::stringstream ss(line);
        etf record;
        
        if (ss >> record) {
            if (record.total_share == 0.0){
                continue;
            }

            if (!has_etf(record.name)){
                continue;
            }

            record.yymmdd = yymmdd;
            pool.insert(record.code, record);
        } else {
            std::cout << "failed=========== 第 " << line_no << " 行解析失败！" << std::endl;
            std::cout << "  原始行内容: [" << line << "]" << std::endl;
            exit(0);
        }
    }
    infile.close();
}

void files_to_etfs(const std::vector<std::string>& files_to_process, etfs& pool) {

    if (files_to_process.empty()) {
        return;
    }

    for (const auto& file : files_to_process) {

        read_etf_records(file, pool);

    }

    for (const auto& [code, records] : pool.items) {
         print__headers("etf", etf_table_cols);

        // 遍历该代码下的所有日度记录（内层遍历 std::vector<etf>）
        for (const auto& rec : records) {

            print_etf_data(rec, etf_table_cols);

            // std::cout << "  日期: " << rec.yymmdd
            //         << " | 名称: " << rec.name
            //         << " | 现价: " << rec.price
            //         << " | 涨幅: " << rec.pct_chg << "%"
            //         << " | 涨跌: " << rec.change
            //         << " | 总股本: ";
            // if (rec.total_share.has_value()) {
            //     std::cout << *rec.total_share;
            // } else {
            //     std::cout << "--";
            // }
            // std::cout << "\n";
        }



        //  print__headers("etf", etf_table_cols);
    }

    return;
}
