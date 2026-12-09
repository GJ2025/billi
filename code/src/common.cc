#include "common.h"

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
