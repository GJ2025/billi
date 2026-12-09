#ifndef COMMON_H
#define COMMON_H

#include <cctype>
#include <cstdlib>   
#include <unistd.h>
#include <cstddef>
#include <fstream>
#include <iconv.h>
#include <string>
#include <vector>
#include <iostream>
#include <filesystem>
#include <iconv.h>
#include <span>
#include <vector>
#include <string>
#include <unordered_map>


namespace fs = std::filesystem;

#define WAN 10000
#define QIAN 1000
#define SHOU 100

struct tickTime {
    int hour = 0;
    int minute = 0;
};

struct hits {
    int hit_rules = 0;
    int hit_dir = 0;
    int all_dir = 0;
};

inline std::string format_tick_time(const tickTime& t) {
    char buf[16];
    // 如果需要带冒号的格式（如 "09:35"）
    std::snprintf(buf, sizeof(buf), "%02d:%02d", t.hour, t.minute);
    
    // 如果需要纯数字无冒号拼接（如 "0935"），请改成：
    // std::snprintf(buf, sizeof(buf), "%02d%02d", t.hour, t.minute);
    
    return std::string(buf);
}

extern std::vector<std::string> buffered_files;


inline double pct(double target, double base){
    return ((target - base) / base) * 100.0;
}

#include <cmath>

inline double pct_base(double target, double base) {
    if (base == 0.0) return 0.0; // 防止除以零
    double pct = (target / base) * 100.0;
    // 先乘以 100 四舍五入，再除以 100
    return std::round(pct * 100.0) / 100.0;
}


inline int check_time(const tickTime& self, const tickTime& that) {
    if (self.hour != that.hour) {
        return self.hour - that.hour; // 小时不同直接比小时
    }
    return self.minute - that.minute; // 小时相同时比分钟
}

inline bool is_am_time(const tickTime& t) {

    tickTime that_time{11, 30};

    if (check_time(t, that_time) <= 0){
        return true;
    }

    return false;

}

inline bool after_15(const tickTime& t) {

    tickTime that_time{15, 00};

    if (check_time(t, that_time) > 0){
        return true;
    }else{
        return false;
    }
}

inline bool is_am_end(const tickTime& now,const tickTime& pre) {

    tickTime that_time{11, 30};

    if (check_time(now, that_time) > 0 &&  check_time(pre, that_time) <= 0){
        return true;
    }else{
        return false;
    }
}

inline bool is_tick_time_end(const tickTime& now,const tickTime& pre, tickTime this_time) {


    if (check_time(now, this_time) > 0 &&  check_time(pre, this_time) <= 0){
        return true;
    }else{
        return false;
    }
}

inline std::string format_tick_times(const tickTime& t) {
    std::ostringstream oss;
    
    oss << std::setw(2) << std::setfill('0') << t.hour << ":" 
        << std::setw(2) << std::setfill('0') << t.minute ;
    
    return oss.str();
}

inline std::string get_display_file(const std::string& file) {
    namespace fs = std::filesystem;
    fs::path p(file);
    
    if (p.has_parent_path() && p.has_filename()) {
        return p.parent_path().filename().string() + "/" + p.filename().string();
    }
    return file;
}


inline std::string pct_base_string(double  pct) {
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << pct;
    return oss.str(); // 返回例如 "12.34" 的字符串
}


#include <vector>

template <typename T>
std::vector<T> get_sub_vector(const std::vector<T>& vec, size_t start_index = 0) {
    if (start_index >= vec.size()) {
        return {};
    }
    return std::vector<T>(vec.begin() + start_index, vec.end());
}

inline std::string format_with_sign(int val) {
    if (val > 0) {
        return "+" + std::to_string(val);
    }
    return std::to_string(val); // 负数或 0 保持原样
}

inline std::string extract_date_from_filename(const std::string& filename) {
    std::string pure_name = fs::path(filename).filename().string();
    return (pure_name.length() >= 10) ? pure_name.substr(0, 10) : pure_name;
}

inline bool convert_gbk_to_utf8(const std::string& filepath) {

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

#endif // COMMON_H
