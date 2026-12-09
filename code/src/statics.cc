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
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <filesystem>
#include "common.h"
#include "collect_stream.h"
#include "sig.h"

enum class IsAdjacent {
    Fix,
    Adjacent
};

enum class WhichDirection {
    Up,
    Down
};

enum class CheckWhat {
    Money,
    Volume
};

template <typename F>
int generic_fixed_base_check(const std::vector<DayOutputMetrics>& out_vector, F should_break) {
    if (out_vector.size() < 2){
        return 0;
    } 

    int j = 0;
    for (size_t i = 1; i < out_vector.size(); ++i) {
        if (should_break(out_vector[0].metrics, out_vector[i].metrics)){
            break;
        } 
        ++j;
    }
    return j;
}

template <typename F>
int generic_adjacent_check(const std::vector<DayOutputMetrics>& out_vector, F should_break) {
    if (out_vector.size() < 2){
        return 0;
    } 

    int j = 0;
    for (size_t i = 0; i + 1 < out_vector.size(); ++i) {
        if (should_break(out_vector[i].metrics, out_vector[i + 1].metrics)){
            break;    
        } 
        ++j;
    }
    return j;
}

int metrics_check_price(const std::vector<DayOutputMetrics>& out_vector, CheckWhat what, IsAdjacent adjacent, WhichDirection wd) {

    // 修复：在捕获列表中加入 what（或者使用 [=] 隐式捕获所有外层变量）
    auto pred = [wd, what](const auto& base, const auto& curr) {
        if (wd == WhichDirection::Down) {
            if (what == CheckWhat::Money) {
                return base.closing_price >= curr.closing_price;
            } else {
                return metrics_total_volume(base) >= metrics_total_volume(curr);
            }
        } else {
            if (what == CheckWhat::Money) {
                return base.closing_price < curr.closing_price;
            } else {
                return metrics_total_volume(base) < metrics_total_volume(curr);    
            }
        }
    };

    if (adjacent == IsAdjacent::Adjacent) {
        return generic_adjacent_check(out_vector, pred);
    } else {
        return generic_fixed_base_check(out_vector, pred);
    }
}

int metrics_price_check_adjacent(const std::vector<DayOutputMetrics>& out_vector, CheckWhat what, IsAdjacent adjacent) {

    int down_day = metrics_check_price(out_vector, what, adjacent, WhichDirection::Down);
    int up_day = metrics_check_price(out_vector, what, adjacent, WhichDirection::Up);

    if (down_day != 0) {
        return 0 - down_day;
    }

    if (up_day != 0){
        return up_day;
    }

    return 0;
}

int metrics_volume_check_adjacent(const std::vector<DayOutputMetrics>& out_vector, CheckWhat what, IsAdjacent adjacent) {

    int down_day = metrics_check_price(out_vector, what, adjacent, WhichDirection::Down);
    int up_day = metrics_check_price(out_vector, what, adjacent, WhichDirection::Up);

    if (down_day != 0) {
        return 0 - down_day;
    }

    if (up_day != 0){
        return up_day;
    }

    return 0;
}


void dig_topN(const Top_st& top10, topN& topN, int n){

    for(int i =0; i < n && (unsigned int)i < top10.records.size(); i++){
        if (top10.records[i].bs_type == "B"){
            topN.net += top10.records[i].volume;
            topN.b++;
        }else if (top10.records[i].bs_type == "S"){
            topN.net -= top10.records[i].volume;
            topN.s++;
        }else{}
    }

    return;

}

void metry_vector_summary(const std::vector<DayOutputMetrics>& out_vector, VectorStats& stats, int topN){

    size_t i =0;
    stats.a.resize(10);

    for (i = 0; i < 5; i++){
        stats.price_day_adjacent.push_back(metrics_price_check_adjacent(get_sub_vector(out_vector,i), CheckWhat::Money, IsAdjacent::Adjacent));
        stats.volume_day_adjacent.push_back(metrics_volume_check_adjacent(get_sub_vector(out_vector,i), CheckWhat::Volume, IsAdjacent::Adjacent));
    }

    stats.price_day_fix = metrics_price_check_adjacent(out_vector, CheckWhat::Money, IsAdjacent::Fix);
    stats.volume_day_fix = metrics_price_check_adjacent(out_vector, CheckWhat::Volume, IsAdjacent::Fix);

    for (i = 0; i < 6; i++){
        metry_summary(out_vector[i], stats.a[i]);
    }

    for (i = 0; i < 5; i++){
        stats.a[i].all_will_netin_pct = (stats.a[i].all_will_netin - stats.a[i+1].all_will_netin) / std::abs(stats.a[i+1].all_will_netin);
        stats.a[i].all_price_netin_pct = (stats.a[i].all_price_netin - stats.a[i+1].all_price_netin) / std::abs(stats.a[i+1].all_price_netin);


        stats.a[i].strip_will_netin_pct = (stats.a[i].strip_will_netin - stats.a[i+1].strip_will_netin) / std::abs(stats.a[i+1].strip_will_netin);
        stats.a[i].strip_price_netin_pct = (stats.a[i].strip_price_netin - stats.a[i+1].strip_price_netin) / std::abs(stats.a[i+1].strip_price_netin);

        stats.a[i].all_netin = stats.a[i].all_will_netin > 0 && stats.a[i].all_price_netin > 0 && stats.a[i].all_will_netin_pct > 0 && stats.a[i].all_price_netin_pct > 0;
        stats.a[i].middle_netin = stats.a[i].strip_will_netin > 0 && stats.a[i].strip_price_netin > 0 && stats.a[i].strip_will_netin_pct > 0 && stats.a[i].strip_price_netin_pct > 0;
        // stats.a[i].middle_netin = stats.a[i].strip_will_netin > 0 && stats.a[i].strip_price_netin > 0 ;
    }

    for (i = 5; i > 1 ; i--){
        size_t j = i-1;

        if (stats.a[j].pct_change_base_pre > 0){
             stats.money_in_and_price_up_nt = 0;
        }else if (stats.a[j].all_netin && stats.a[j].pct_change_base_pre <= 0){
            stats.money_in_and_price_up_nt++;
        }
    }

    if (stats.a[0].pct_change_base_pre > 0){
        stats.money_in_and_price_up_nt = 0;
    }

    dig_topN(out_vector[0].top10, stats.N, topN);

    return;
}
