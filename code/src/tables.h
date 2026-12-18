#ifndef TABLES_H
#define TABLES_H

#include "opts.h"

struct Col {
    std::string name;
    int width;
    int precision = 0;  
    bool show_pos = false;
    bool visible = true;
};


#define TOP10_WIDTH 12

std::vector<tickTime> generate_sz_tick_times(size_t cnt , int interval_minutes);

inline void init_tick_columns(std::vector<Col>& cols) {
    cols.clear();
    cols.push_back({"Date", 11});

    std::vector<tickTime> tick_times = generate_sz_tick_times(opts.tseq.cnt, opts.tseq.intervel);

    for (size_t j = 0; j < tick_times.size(); ++j) {
        cols.push_back({format_tick_time(tick_times[j]), 8});
    }
}

inline std::string format_top(size_t j) {
    char buf[32];
    // 如果需要带冒号的格式（如 "09:35"）
    std::snprintf(buf, sizeof(buf), "top%lu", j);
    
    // 如果需要纯数字无冒号拼接（如 "0935"），请改成：
    // std::snprintf(buf, sizeof(buf), "%02d%02d", t.hour, t.minute);
    
    return std::string(buf);
}

inline void init_topN_table(std::vector<Col>& cols, int topN) {
    cols.clear();
    cols.push_back({"Date", 11});

    for (size_t j = 0; j < (size_t)topN; ++j) {
        cols.push_back({format_top(j), TOP10_WIDTH, 0, true});
    }

    cols.push_back({"buy_t", 7, 0, true});
    cols.push_back({"sale_t", 7, 0, true});
    cols.push_back({"NET", 7, 0, true, true});
    cols.push_back({"DIS", 7, 0, true, true});

    cols.push_back({"Pct_925", 9, 2, true, false});
    cols.push_back({"Pct_Pre", 9, 2, true, true});
    cols.push_back({"Close", 5, 1, true, false});

    return;
}




inline const std::vector<Col> will_top10_cols = {
    {"Date", 11}, 
    {"top1", TOP10_WIDTH, 0, true},
    {"top2", TOP10_WIDTH, 0, true},
    {"top3", TOP10_WIDTH, 0, true},
    {"top4", TOP10_WIDTH, 0, true},
    {"top5", TOP10_WIDTH, 0, true},
    {"top6", TOP10_WIDTH, 0, true},
    {"top7", TOP10_WIDTH, 0, true},
    {"top8", TOP10_WIDTH, 0, true},
    {"top9", TOP10_WIDTH, 0, true},
    {"top10", TOP10_WIDTH, 0, true},

    {"buy_t", 7, 0, true},
    {"sale_t", 7, 0, true},
    {"sub_t", 7, 0, true, true},

    {"Pct_925", 9, 2, true, false},
    {"Pct_Pre", 9, 2, true, true},   
    {"Close", 5, 1, true, false}
};


inline const std::vector<Col> will_price_table_cols = {
    {"Date", 11}, 
    {"Buy-Dn", 12, 0, false, true}, 
    {"Buy-Kp", 12, 0, false, true},  
    {"Buy-Up", 12, 0, false, true},
    {"Sale-Dn", 12, 0, false, true}, 
    {"Sale-Kp", 12, 0, false, true}, 
    {"Sale-Up", 12, 0, false, true}, 
    {"Neutral-Dn", 12, 0, false, true},
    {"Neutral-Kp", 12, 0, false, true},  
    {"Neutral-Up", 12, 0, false, true},
    {"Buy", 12, 0}, 
    {"Sale", 12, 0},
    {"Neutral", 12, 0},    
    {"Up", 12, 0}, 
    {"Dn", 12, 0},
    {"Kp", 12, 0}, 
    // {"Buy_p", 12, 5},
    // {"Sale_p", 12, 5}, 
    {"WILL-Net", 10, 0, true}, 
    {"PRICE-Net", 12, 0, true},     
    {"Money", 12, 0},  
    {"Volume", 8, 0},
    {"Pre", 8, 2},     
    {"StartCh", 9, 2, true}, 
    {"Pct_925", 9, 2, true},
    {"Pct_Pre", 9, 2, true},   
    {"Close", 5, 2, false, true}
};

#define PR_WIDTH 3

inline const std::vector<Col> will_price_ratio_table_cols = {
    {"Date", 11}, 
    {"Buy-Dn", 12, PR_WIDTH, false, true}, 
    {"Buy-Kp", 12,  PR_WIDTH, false, true}, 
    {"Buy-Up", 12,  PR_WIDTH, false, true}, 
    {"Sale-Dn", 12,  PR_WIDTH, false, true}, 
    {"Sale-Kp", 12,  PR_WIDTH, false, true}, 
    {"Sale-Up", 12,  PR_WIDTH, false, true},  
    {"Neutral-Dn", 12,  PR_WIDTH, false, true}, 
    {"Neutral-Kp", 12,  PR_WIDTH, false, true},   
    {"Neutral-Up", 12,  PR_WIDTH, false, true}, 
    {"Buy", 12 , PR_WIDTH, false}, 
    {"Sale", 12, PR_WIDTH, false},
    {"Neutral", 12, PR_WIDTH, false},    
    {"Up", 12, PR_WIDTH, false}, 
    {"Dn", 12, PR_WIDTH, false},
    {"Kp", 12, PR_WIDTH, false}, 
    {"Buy_p", 12, 0, false, false},
    {"Sale_p", 12, 0, false, false}, 
    {"WILL-Net", 10, PR_WIDTH, true}, 
    {"PRICE-Net", 12, PR_WIDTH, true},     
    {"Money", 12, 0, false},  
    {"Volume", 8, 0, false},
    {"Pre", 8, 2, false},     
    {"StartCh", 9, 2, true}, 
    {"Pct_925", 9, 2, true},
    {"Pct_Pre", 9, 2, true},   
    {"Close", 5, 2, false, true}
};

inline const std::vector<Col> signal_table_cols = {
    {"File", 40,true},
    {"WNetIn", 9, 0, true, true}, 
    {"PNetIn", 9, 0, true, true},
    {"WNET-P", 6, 2, true, true},
    {"PNET-P", 6, 2, true, true},
    {"Strip-W", 9, 0, true, true}, 
    {"Strip-P", 9, 0, true, true}, 
    {"WNET-P", 6, 2, true, true},
    {"PNET-P", 6, 2, true, true},
    {"pvolume", 16},
    {"pday", 16},
    {"Bgp", 5,2},
    {"Sgp", 5,2},
    {"Pct0", 5, 2, true},
    {"Pct1", 5, 2, true},
    {"Top10", 12},
    {"int", 3},
    {"REASON", 12}
};

static const std::vector<Col> will_table_cols = {
    {"Date", 11}, 
    {"Super-Buy", 12, 0, false, false}, 
    {"Super-Sale", 10, 0, false, false}, 
    
    {"Big-Buy", 12, 0, false, false},  
    {"Big-Sale", 12, 0, false, false},   
   
    {"Mid-Buy", 12, 0, false, false},    
    {"Mid-Sale", 12, 0, false, false},   
    
    {"Small-Buy", 9, 0, false, false},  
    {"Small-Sale", 10, 0, false, false}, 
    
    {"Super-NET", 9, 0, true},
    {"Big-NET", 9, 0, true},    
    {"Mid-NET", 9, 0, true},
    {"Small-NET", 9, 0, true},
    {"Tot-NET", 9, 0, true},

    {"Tot-Buy", 12, 0, false, true},    
    {"Tot-Sale", 12, 0, false, true},
    {"Tot-Neutral", 12, 0, false, true}, 

    {"Money", 12, 0, false},     
    {"Volume", 7, 0, false},
    {"Pre", 5, 2, false},        
    {"StartCh", 5, 2, true},    
    {"Pct_925", 5, 2, true, true},
    {"Pct_pre", 9, 2, true, true},  
    {"Close", 5, 2, false, true}
};

static const std::vector<Col> price_table_cols = {
    {"Date", 11},

    {"Super-Up", 9, 0, false, false}, 
    {"Super-Dn", 9, 0, false, false}, 
    

    {"Big-Up", 9, 0, false, false},  
    {"Big-Dn", 9, 0, false, false},   
    
    {"Mid-Up", 9, 0, false, false},  
    {"Mid-Dn", 9, 0, false, false}, 
    

    {"Small-Up", 9, 0, false, false}, 
    {"Small-Dn", 9, 0, false, false}, 
    

    {"Super-NET", 9, 0, true},
    {"Big-NET", 9, 0, true},
    {"Mid-NET", 9, 0, true},
    {"Small-NET", 9, 0, true},
    {"ToNET", 9, 0, true},

    {"Tot-Up", 12, 0, false},  
    {"Tot-Dn", 12, 0, false},
    {"Tot-KEEP", 12, 0, false},

    {"K/AL", 4, 2, false},

    {"Money", 12, 0, false},   
    {"Volume", 7, 0, false},
    {"Pre", 5, 2, false},      
    {"StartCh", 5, 2, true},  
    {"Pct_925", 5, 2, true, true}, 
    {"Pct_pre", 9, 2, true, true},  
    {"Close", 5, 2}
};


static const std::vector<Col> data_all_table_cols = {
    // 成员顺序: { name, width, precision, show_pos, visible }
    {"Date", 11, 0, false, true},            
    {"Ticks", 5, 0, false, true},            
    {"AM-volume(W)", 12, 0, false, false},   
    {"AM-Money(W)", 11, 0, false, false},    
    
    {"AM-M-P", 6, 1, false, true},           
    {"Vol/Tick", 8, 0, false, true},         

    {"AM-NET", 11, 0, true, false},          
    {"PM-NET", 11, 0, true, false},          
    {"AM-P-NET", 11, 0, true, false},        
    {"PM-P-NET", 11, 0, true, false},        

    {"WNET", 8, 0, true, true},              
    {"PNET", 8, 0, true, true},              

    {"WillP", 8, 2, true, true},             
    {"PRICEP", 8, 2, true, true},            

    {"Strip-W", 8, 0, true, true},           
    {"Strip-P", 8, 0, true, true},           

    {"Distribute_M", 24, 0, false, false},   
    {"Distribute_V", 24, 0, false, true},    
    {"Money", 11, 0, false, true},           
    {"Volume", 9, 0, false, true},           

    {"NET/Money", 9, 1, true, false},        

    {"AvgP", 7, 2, false, true}, 
    {"lowDis", 7, 2, false, true},             
    {"1st", 10, 2, true, true},              
    {"Star%", 5, 2, true, true},             
    {"Avg%", 5, 2, true, false},             
    {"AM-C", 5, 0, false, false},            
    {"AM-P%", 5, 2, true, false},            
    {"BaAvg%", 5, 2, true, false},           
    {"P925", 5, 2, true, true},              
    {"Ppre", 5, 2, true, true},              
    {"Close", 5, 2, false, true},            

    {"Divergence", 20, 0, false, true}       
};

static const std::vector<Col> data_b_pressure_table_cols = {
    {"Date", 11},
    {"Buy0", 8, 0},
    {"Sale0", 8, 0}, 
    {"Buy1", 8, 0},
    {"Sale1", 8, 0},
    {"Buy0_R", 12, 2},
    {"Sale0_R", 12, 2},
    {"Buy1_R", 12, 2},
    {"Sale1_R", 12, 2},
    {"ABuy_R", 12, 2},
    {"ASale_R", 12, 2},    
    {"WILL-Net", 10, 0, true, false}, 
    {"PRICE-Net", 12, 0, true, false},     
    {"Money", 12, 0, false, false},  
    {"Volume", 8, 0, false, false},
    {"Pre", 8, 2, false, false},     
    {"StartCh", 9, 2, true, false}, 
    {"Pct_925", 9, 2, true},
    {"Pct_Pre", 9, 2, true},   
    {"Close", 5, 2, false, true}
};

static const std::vector<Col> etf_table_cols = {
    {"Date", 11},
    {"name", 8, 0},
    {"total_share", 8, 2},
    {"change", 8, 2, true}
};

static const std::vector<Col> tseq_data_all_table_cols = {
    {"Date", 11, 0, false, true}, 
    {"Ticks", 5, 0, false, false}, 
    {"AM-volume(W)", 12, 0, false, false},
    {"AM-Money(W)", 11, 0, false, false}, 
    {"AM-Money%", 11, 0, false, false}, 
    {"V/Tick", 6, 0, false, false}, 

    {"AM-NET", 11, 0, false, false}, 
    {"PM-NET", 11, 0, false, false},
    {"AM-P-NET", 11, 0, false, false}, 
    {"PM-P-NET", 11, 0, false, false}, 

    {"WNET", 8, 0, true, true},
    {"PNET", 8, 0, true, true},

    {"WillP", 8, 2, true, true},
    {"PRICEP", 8, 2, true, true},

    {"Strip-W", 8, 0, false, false},
    {"Strip-P", 8, 0, false, false},

    {"Distribute_M", 24, 0, false, false},
    {"Distribute_V", 24, 0, false, true},
    {"Money", 11, 0, false, true},
    {"Volume", 9, 0, false, true}, 
    
    {"NET/Money", 9, 0, false, false},

    {"AvgPrice", 9, 2, false, true},
    {"1st", 8, 2, true, true}, 
    {"StartCh%", 8,  2, true, false}, 
    {"AvgPct%", 8, 2, true, false},
    {"AM-Close", 8, 0, true, false}, 
    {"AM-Pct%", 8, 2, true, false},
    {"BaseAvg%", 8, 2, true, false},  
    {"Pct_925", 9, 2, true, false},
    {"Pct_pre", 9, 2, true, true}, 
    {"Close", 7, 2, false, true},

    {"Divergence", 20, 0, false, false}
};


static const std::vector<Col> test_table_cols = {
    {"Date", 11}, 
    {"Ticks", 5, false}, 
    {"AM-inflow", 13},
    {"AM-Buy", 13},
    {"AM-outflow", 13}, 
    {"AM-Sale", 13}, 
    {"PM-inflow", 13},
    {"PM-Buy", 13},
    {"PM-outflow", 13}, 
    {"PM-Sale", 13},
};


#endif // TABLES_H
