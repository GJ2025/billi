#include "common.h"
#include "etf.h"

void read_etf_records(const std::string& filename, etfs& pool) {
    std::ifstream infile(filename);
    std::string line;

    std:: string short_filename = extract_filename(filename);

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
            pool.insert(record.code, record);
        } else {
            std::cout << "failed=========== 第 " << line_no << " 行解析失败！" << std::endl;
            std::cout << "  原始行内容: [" << line << "]" << std::endl;
            exit(0);
        }
    }
    infile.close();
}

void files_to_etfs(const std::vector<std::string>& files_to_process) {

    etfs pool;

    if (files_to_process.empty()) {
        return;
    }

    for (const auto& file : files_to_process) {

        read_etf_records(file, pool);

    }

    return;
}
