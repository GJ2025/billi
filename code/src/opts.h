#ifndef OPTS_H
#define OPTS_H

#include <string>
#include <iostream>
#include <sstream>
#include <vector>
#include <unistd.h>
#include "time_seq.h"

struct ProgramOptions {
    bool show_price = false;
    bool show_all = false;
    bool show_b_pressure = false;
    bool show_etf = false;
    bool show_will = false;
    bool show_super = false;
    bool show_big = false;
    bool show_middle = false;
    bool show_small = false;
    bool show_total = false;
    bool show_super_ratio = false;
    bool show_big_ratio = false;
    bool show_middle_ratio = false;
    bool show_small_ratio = false;
    bool show_total_ratio = false;
    bool show_sz = false;
    bool show_t= false;
    bool show_static= false;
    bool show_top= false;
    SeqTime tseq;
    size_t show_limit = 10000;
    size_t pre_day = 0;
    std::string lvmeng_dir_path;
    std::string data_dir_path;

    bool check_file() const {
        if (data_dir_path.empty()) {
            return true;
        }
        return false;
    }

    bool check_Dir() const {
        return !check_file();
    }
};

#define FLAGS_NUM 16


int parse_opt(int argc, char* argv[], ProgramOptions& opts);

extern bool ProgramOptions::* const flags[FLAGS_NUM];

extern ProgramOptions opts;

#endif // OPTS_H
