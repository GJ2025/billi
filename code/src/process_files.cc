#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <cctype>
#include <filesystem> 
#include <algorithm>  
#include <cmath>       
#include <cstdlib>   
#include <unistd.h>
#include <unordered_map>
#include <string> 
#include <fstream>
#include <sstream>
#include <iconv.h>
#include "common.h"
#include "tick_types.h"
#include "process_files.h"

namespace fs = std::filesystem;

bool convert_gbk_to_utf8(const std::string& filepath) {

    std::ifstream ifs(filepath, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) return false;
    
    std::streamsize size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);

    std::string content;
    content.resize(size);
    if (!ifs.read(&content[0], size)) {
        return false;
    }
    ifs.close();

    if (content.empty()) return true;

    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(content.data());
    size_t len = content.size();
    size_t ascii_count = 0;
    for (size_t i = 0; i < len; ++i) {
        if (bytes[i] <= 0x7F) ascii_count++;
    }

    if (ascii_count == len) {
        if (content.find('\r') == std::string::npos) {
            return true; 
        }
    }


    iconv_t cd = iconv_open("UTF-8", "GBK");
    if (cd == (iconv_t)-1) return false;

    char* inbuf = const_cast<char*>(content.data());
    size_t inbytesleft = content.size();
    
    std::vector<char> outbuf(inbytesleft * 3 + 256);
    char* outptr = outbuf.data();
    size_t outbytesleft = outbuf.size();
    size_t original_outsize = outbytesleft;

    if (iconv(cd, &inbuf, &inbytesleft, &outptr, &outbytesleft) == (size_t)-1) {
        iconv_close(cd);
        return false;
    }
    iconv_close(cd);

    size_t converted_size = original_outsize - outbytesleft;

    std::string final_content;
    final_content.reserve(converted_size);
    
    for (size_t i = 0; i < converted_size; ++i) {
        char c = outbuf[i];
        if (c == '\r') {
            final_content.push_back('\n');
            if (i + 1 < converted_size && outbuf[i + 1] == '\n') {
                i++; 
            }
        } else {
            final_content.push_back(c);
        }
    }
 
    std::ofstream ofs(filepath, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    ofs.write(final_content.data(), final_content.size());
    
    return true;
}

std::string getDateOffset(int offsetDays = 0) {
    // 1 天 = 24 小时；offsetDays = 1 表示往前推 1 天（昨天）
    using Days = std::chrono::duration<long long, std::ratio<86400>>;
    auto target_tp = std::chrono::system_clock::now() - Days(offsetDays);

    std::time_t target_t = std::chrono::system_clock::to_time_t(target_tp);

    std::tm tm_buf{};
    localtime_r(&target_t, &tm_buf);

    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d");
    return oss.str();
}

int files_list(const std::string& dir_path, size_t end_left_0, size_t end_left_1, std::vector<std::string>& files_to_process) {

    if (!fs::exists(dir_path) || !fs::is_directory(dir_path)) {
        std::cerr << "Error: Invalid directory path: " << dir_path << std::endl;
        return 1;
    }

    files_to_process.clear();
    for (const auto& entry : fs::directory_iterator(dir_path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            convert_gbk_to_utf8(entry.path().string());
            files_to_process.push_back(entry.path().string());
        }
    }
    std::sort(files_to_process.begin(), files_to_process.end());

    if (files_to_process.empty()) {
        std::cout << "Info: No valid .txt data files found. IN " << dir_path <<std::endl;
        return -1; 
    }

    // const auto& backfile = files_to_process.back();
    // std::string data_str = extract_date_from_filename(backfile);
    // std::string pre_day_str = getDateOffset(0);

    // if (data_str != pre_day_str){
    //     return -2;
    // }

    if (end_left_0 == 0){
        return 0;
    }

    if (files_to_process.size() > end_left_0){
        files_to_process.assign(files_to_process.end() - end_left_0, files_to_process.end() - end_left_1);   
    }else {
        files_to_process.assign(files_to_process.begin()  , files_to_process.end() - end_left_1);   

    }

    files_to_process.shrink_to_fit();

    return 0;
}

std::string extract_stock_code(const std::string& filepath) {
    size_t underscore_pos = filepath.rfind('_');
    if (underscore_pos == std::string::npos) {
        return "";
    }
    
    size_t dot_pos = filepath.find('.', underscore_pos);
    if (dot_pos == std::string::npos || dot_pos <= underscore_pos + 1) {
        return "";
    }
    
    return filepath.substr(underscore_pos + 1, dot_pos - underscore_pos - 1);
}


void dir_map_code(const std::string& data_dir_path, std::unordered_map<std::string, std::string>& code_path_map) {

    if (!fs::exists(data_dir_path) || !fs::is_directory(data_dir_path)) {
        std::cerr << "Invalid directory path: " << data_dir_path << std::endl;
        return;
    }

    for (const auto& entry : fs::directory_iterator(data_dir_path)) {
        if (entry.is_directory()) {
            std::string dir_name = entry.path().filename().string();

            if (should_skip_directory(dir_name)) {
                continue;
            }

            std::vector<std::string> files_to_process;

            files_list(entry.path().string(), 1, 0, files_to_process);

            if (files_to_process.size() != 0){
                std::string key = extract_stock_code(files_to_process[0]);
                std::string value = entry.path().string();
                code_path_map[key] = value; 
            }
        }
    }

    return;

}

std::string get_current_date_yyyymmdd() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);

    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &now_c);
#else
    localtime_r(&now_c, &tm_buf);
#endif

    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y%m%d");
    return oss.str();
}


void process_files_IN_ALL(const std::vector<std::string>& files_to_process, const std::unordered_map<std::string, std::string>& code_2_path) {
    for (const auto& file_path : files_to_process) {
        std::string code = extract_stock_code(file_path);
        if (code.empty()){
          continue;  
        }

        auto it = code_2_path.find(code);
        if (it != code_2_path.end()) {
            std::cout << "Match found - Code: " << code << " -> File: " << file_path << "," << it->second << std::endl;

            fs::path src_path(file_path);
            fs::path dest_path = fs::path(it->second) / src_path.filename();
            
            std::error_code ec;

            if (fs::exists(dest_path, ec)) {
                fs::remove(dest_path, ec);
            }

            fs::rename(src_path, dest_path, ec);
            if (ec) {

                fs::copy_file(src_path, dest_path, fs::copy_options::overwrite_existing, ec);
                if (!ec) {
                    fs::remove(src_path, ec);
                } else {
                    std::cerr << "Error moving file: " << ec.message() << std::endl;
                }
            }
        }
    }
}