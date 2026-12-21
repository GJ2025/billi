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
#include "opts.h"
#include "tick_types.h"
#include "process_files.h"
#include "time_seq.h"
#include "show.h"
#include "collect_stream.h"
#include "statics.h"

int Check_sub_condition(VectorStats& v_stats);

int signals_from_metrics(size_t size, const std::vector<DayOutputMetrics>& out_vector, VectorStats& v_stats) {
    if (size < 2 ||  size > out_vector.size()) {
        return 0;
    }

    int  hit = 0;


    hit = Check_sub_condition(v_stats);    


    return hit;
}

int Check_sub_condition(VectorStats& v_stats){


    v_stats.fld = v_stats.price_day_adjacent[0] < 0 && v_stats.volume_day_adjacent[0] > 0;
    v_stats.slz = v_stats.price_day_adjacent[0] > 0 && v_stats.volume_day_adjacent[0] < 0;

    bool fldslz = v_stats.fld || v_stats.slz;

    const TradeCategoryStats& a0 = v_stats.a[0];

    std::vector<SubCondition> sub_conditions = {
        {
            !fldslz && v_stats.money_in_and_price_up_nt >=2 ,
            "M_IN_NT_UP"
        },
        {
            !fldslz && a0.all_netin && a0.pct_change_base_pre < 0,
            "A"
        },
        {
            !fldslz && a0.middle_netin && a0.pct_change_base_925 < 0,
            "M"
        },
        {
            !fldslz &&  (a0.pct_change_base_925 < 0 || a0.pct_change_base_pre < 0) && v_stats.N.b ==10 ,
            "10"
        },                
    };


    for (const auto& sc : sub_conditions) {
        if (sc.satisfied) {
            v_stats.desc.push_back(sc.description);
        }
    }

    return v_stats.desc.size();
}