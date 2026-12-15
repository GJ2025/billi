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
#include "sig.h"
#include "statics.h"
#include "etf.h"


#define PRICE_THRESHOLD 0.05
std::vector<std::string> buffered_files;
std::unordered_map<std::string, std::string> code_path_map;

ProgramOptions opts;

bool record_should_process(TickRecord& record);
void process_last_record(DailyMetrics& metrics, Burst_st& burst, TickRecord record, double pre_price, Top_st& top10);
void process_first_record(DailyMetrics& metrics, Burst_st& burst, TickRecord record, double pre_closing_price);

bool is_loading_data(const std::string& str) {
    if (str.empty()) return false;
    return std::isdigit(static_cast<unsigned char>(str[0]));
}

std::string extract_company_id(const std::string& filename) {
    std::string pure_name = fs::path(filename).stem().string(); 
    
    size_t underscore_pos = pure_name.find('_');
    if (underscore_pos != std::string::npos) {
        std::string part1 = pure_name.substr(0, underscore_pos);
        std::string part2 = pure_name.substr(underscore_pos + 1);
        
        if (part1.find('-') != std::string::npos) return part2;
        if (part2.find('-') != std::string::npos) return part1;
        
        return (part1.length() < part2.length()) ? part1 : part2;
    }
    
    return pure_name;
}

bool check_company_id_match(const std::string& file_path, const std::string& target_company_id) {
    std::string current_company_id = extract_company_id(file_path);
    if (current_company_id != target_company_id) {
        std::cout << "[Skip File] Mismatched Company (" 
                  << current_company_id << " != " << target_company_id 
                  << "): " << fs::path(file_path).filename().string() << std::endl;
        return false;
    }
    return true;
}


bool is_filled_tick(const DayOutputMetrics& out){
    bool had_one = (out.metrics.ticks_count > 0 && out.metrics.closing_price > 0.0);
    return had_one;
}

void update_head_tick_data(HeadTickData& head_data, const TickRecord& record) {
    if (record.time.find("09:24") == 0) {
        head_data.pre_924 = head_data.v_924;
        head_data.v_924 = record;
    } else if (record.time.find("09:25") == 0) {
        head_data.v_925 = record;
    }
}

void calculate_head_tick_changes(HeadTickData& head_data) {
    auto calc_pct = [](double target, double base) -> double {
        if (base <= 0.0){
            return 0.0;
        }    
        
        return ((target - base) / base) * 100.0;
    };

    if (!head_data.v_924.time.empty()) {
        head_data.ratio_change_924 = calc_pct(head_data.v_925.price, head_data.v_924.price);
    }
    
    if (!head_data.pre_924.time.empty()) {
        head_data.ratio_change_pre_924 = calc_pct(head_data.v_925.price, head_data.pre_924.price);
    }
}

void process_head_data(DailyMetrics& metrics, const TickRecord& record) {
    if (metrics.head_data.v_925.time.empty()) {
        if (record.time.find("09:24") == 0 || record.time.find("09:25") == 0) {
            update_head_tick_data(metrics.head_data, record);
        }
    }
    
    if (!metrics.head_data.v_925.time.empty() && !metrics.head_calculated) {
        calculate_head_tick_changes(metrics.head_data);
        metrics.head_calculated = true; 
    }
}

void update_metrics_by_record(DailyMetrics& metrics, const TickRecord& record){
    metrics.ticks_count++;
    metrics.closing_price = record.price;

    trade am_trade;
    trade pm_trade;

    size_t volume = record.volume * 100; 
    double money = record.price * volume;

  if (is_am_time(record.t)) {

        if (record.bs_type == "B"){
            metrics.am_bsn.buy.money += money;
            metrics.am_bsn.buy.volume += volume;        
        }else if (record.bs_type == "S"){
            metrics.am_bsn.sale.money += money;
            metrics.am_bsn.sale.volume += volume;      
        }else{
            metrics.am_bsn.neutral.money += money;
            metrics.am_bsn.neutral.volume += volume;            
        } 
    }else {

        if (record.bs_type == "B"){
            metrics.pm_bsn.buy.money += money;
            metrics.pm_bsn.buy.volume += volume;         
        }else if (record.bs_type == "S"){
            metrics.pm_bsn.sale.money += money;
            metrics.pm_bsn.sale.volume += volume;     
        }else{
            metrics.pm_bsn.neutral.money += money;
            metrics.pm_bsn.neutral.volume += volume;  
        } 
    }

    this_bsn_add(metrics.am_bsn, am_trade);

    this_bsn_add(metrics.pm_bsn, pm_trade);

    metrics.all_money = am_trade.money + pm_trade.money;
    metrics.all_volume = am_trade.volume + pm_trade.volume;

    metrics.avg_price = metrics.all_money / metrics.all_volume;

    if (metrics.low_price == 0.0 || record.price <= metrics.low_price ){
        metrics.low_price = record.price;
    } 

    if (metrics.high_price == 0.0 || record.price >= metrics.high_price){
        metrics.high_price = record.price;
    } 

    return;
}

void read_tick_records(const std::string& filename, std::vector<TickRecord>& records) {
    std::ifstream infile(filename);
    std::string line;
    records.clear(); 

    std::getline(infile, line); 
    std::getline(infile, line);

    while (std::getline(infile, line)) {
        if (line.empty()) {
            continue;
        } 

        std::stringstream ss(line);
        TickRecord record;
        
        if (ss >> record) {
            if (!record_should_process(record)) {
                continue;
            }
            records.push_back(std::move(record));
        } else {
            std::cout << "failed=========== " << record.time << std::endl;
            exit(0);
        }
    }
    infile.close();
}

#include <algorithm>

// 对 Top_st 中的记录按时间升序排序（早的时间在前）
void sort_top10_by_time(Top_st& top10) {
    std::sort(top10.records.begin(), top10.records.end(), [](const TickRecord& a, const TickRecord& b) {
        return a.time < b.time; // 字符串直接比大小，"09:38" 会排在 "13:05" 前面
    });
}

void parse_tick_records(std::vector<TickRecord>& records, 
                        double prev_closing_price, 
                        DailyMetrics& metrics,  
                        std::vector<tickTime>& tick_times, 
                        std::vector<DailyMetrics>& all_metrics,
                        Top_st& top10) {

    TickRecord pre_record;
    Burst_st burst;
    size_t tick_idx = 0;

    for (const auto& record : records) {
        process_first_record(metrics, burst, record, prev_closing_price);

        if (pre_record.full() && record_change(record, pre_record)) {
            update_metrics_stream(record.t, metrics.header, burst, top10);
        }

        if (tick_idx < tick_times.size() && check_time(record.t, tick_times[tick_idx]) > 0) {
            all_metrics.push_back(metrics);
            tick_idx++; 
        }

        if (pre_record.full()){
            update_burst(burst, record, pre_record);
        }

        update_metrics_by_record(metrics, record);

        process_last_record(metrics, burst, record, pre_record.price, top10);

        pre_record = record;
    }

    sort_top10_by_time(top10);
}

void parse_tick_file_by_tseq(std::string filename, 
                            double prev_closing_price, 
                            DailyMetrics_range_st& range) {

    std::vector<TickRecord> records;
    read_tick_records(filename, records);

    parse_tick_records(records, prev_closing_price, range.metrics, range.tick_times, range.all_metrics, range.top10);
}

void process_last_record(DailyMetrics& metrics, Burst_st& burst, TickRecord record, double pre_price, Top_st& top10){
    if (last_record(record)) {

        update_metrics_stream(record.t, metrics.header, burst, top10);
        set_metrics_record(metrics, record, RecordType::LAST);
        metrics.this_1457_pirce = pre_price;


        get_record_stream_point(metrics.end_point,  record, pre_price);

    }
}

void process_first_record(DailyMetrics& metrics, Burst_st& burst, TickRecord record, double pre_closing_price){
    if (first_record(record)) {
        set_metrics_record(metrics, record, RecordType::FIRST);

        if (pre_closing_price == 0){
            pre_closing_price = record.price;
        }

        burst_new(burst, record, pre_closing_price);
        metrics.pre_closing_price = pre_closing_price;

        get_record_stream_point(metrics.start_point,  record, pre_closing_price);
    }
}

bool record_should_process(TickRecord& record){

    if (!is_loading_data(record.time)){
        return false;        
    } 

    if (record.deal_count == 0){
        return false;   
    }  

    if (after_15(record.t)){
       return false;   
    } 

    return true;

}

bool process_single_file(const std::string& filename, DayOutputMetrics& out, double prev_closing_price) {

    std::vector<TickRecord> records;
    DailyMetrics_range_st range;
    tickTime am_current = {11, 30};

    range.tick_times.push_back(am_current);
    read_tick_records(filename, records);
    parse_tick_records(records, prev_closing_price, range.metrics, range.tick_times, range.all_metrics, out.top10);

    if (range.metrics.ticks_count == 0) {
        return false;
    }
    
    out.date_str = extract_date_from_filename(filename);
    out.metrics = range.metrics;

    if (range.all_metrics.size() > 0){
        out.am_metrics = range.all_metrics[0];        
    }

    return true;
}

void process_out(DayOutputMetrics& out, DayOutputMetrics& prev_out){

        bsn_action_group dump;
        deal_summary deal_summary_total;
        get_slim_base(out.metrics, RecordScale::TOTAL, dump, deal_summary_total);


        out.historical_total_inflow = prev_out.historical_total_inflow + 
                                        deal_summary_total.bsn.buy.money - deal_summary_total.bsn.sale.money;
        if (is_filled_tick(prev_out)) {
            out.pct_change_base_pre =pct(out.metrics.closing_price, prev_out.metrics.closing_price);
            out.am_pct_change = pct(out.am_metrics.closing_price, prev_out.metrics.closing_price);
            out.start_change = pct(out.metrics.daily_first_record.price, prev_out.metrics.closing_price);
            out.avg_pct_change = pct(out.metrics.avg_price, prev_out.metrics.avg_price);
        }

        out.pct_change_base_925 = pct(out.metrics.closing_price, out.metrics.daily_first_record.price);
        out.pct_price_close_2_low = out.metrics.pct_price_close_2_low = pct_base((out.metrics.closing_price - out.metrics.low_price), (out.metrics.high_price - out.metrics.low_price));

        return;
}

void files_to_metrics(const std::vector<std::string>& files_to_process, std::vector<DayOutputMetrics>& out_vector) {
    out_vector.clear(); 

    DayOutputMetrics prev_out;  
    
    if (files_to_process.empty()) {
        return;
    }

    std::string target_company_id = extract_company_id(files_to_process[0]);
    for (const auto& file : files_to_process) {
        if (!check_company_id_match(file, target_company_id)) {
            std::cout << file << ":" << target_company_id << std::endl;
            continue;
        }

        DayOutputMetrics out;

        if (!process_single_file(file, out, prev_out.metrics.closing_price)) {
             std::cout << file << ":" << __LINE__ << std::endl;
            continue;
        }

        if (out.metrics.ticks_count <= 0) {
            std::cout << file << ":" << __LINE__ << std::endl;
            continue;
        }

        out.middle_metrics = out.metrics;

        sub_record_stream_point(out.middle_metrics.header, out.middle_metrics.start_point);
        sub_record_stream_point(out.middle_metrics.header, out.middle_metrics.end_point);

        process_out(out, prev_out);

        out_vector.push_back(out);
        prev_out = out;
    }

    return;
}

void traverse_files_for_sz(const std::vector<std::string>& files_to_process) {
    
    if (files_to_process.empty()) {
        return;
    }

    std::vector<Col> cols;

    init_tick_columns(cols);

    std::string target_company_id = extract_company_id(files_to_process[0]);

    print__headers("PRICE ", cols);

    for (const auto& file : files_to_process) {
        if (!check_company_id_match(file, target_company_id)) {
            std::cout << file << ":" << target_company_id << std::endl;
            continue;
        }

        
        DailyMetrics_range_st range;
        range.tick_times = generate_sz_tick_times(opts.tseq.cnt, opts.tseq.intervel);
        const std::string date  = extract_date_from_filename(file);

        parse_tick_file_by_tseq(file, 0, range);
        print_tseq_sz(date, range.metrics, range.all_metrics);
    }

    print__headers("PRICE ", cols);
}

void print_metrics(const ProgramOptions& opts,  const std::vector<DayOutputMetrics>& out_vector) {

    DayOutputMetrics prev_out;
    PrintWhat what = PrintWhat::DSEQ; 

    print_headers(opts, what);

    for (const auto& out : out_vector) {

        print_bodys(opts, out.date_str, out.am_metrics, out.middle_metrics, out.metrics, prev_out.metrics, what, out.top10);

        if (out.metrics.ticks_count > 0) {
            prev_out = out;
        }
    }

    print_headers(opts, what);

    std::cout << "\r\n" << std::endl;
}

void print_tseq(const ProgramOptions& opts,  DailyMetrics& metrics, std::vector<DailyMetrics>& all_metrics, DailyMetrics& pre_m) {

    DailyMetrics pre_metrics = pre_m;
    DailyMetrics dump_metrics;
    Top_st dump_top10;
    std::string tshow = format_tick_times(metrics.header.time);
    PrintWhat what = PrintWhat::TSEQ;  

    print_headers(opts, what);

    for (size_t i = 0; i < all_metrics.size() ; ++i) {
        print_bodys(opts, format_tick_times(all_metrics[i].header.time), dump_metrics, dump_metrics, all_metrics[i], pre_metrics, what, dump_top10);

        pre_metrics = all_metrics[i];

        if (all_metrics[i].ticks_count > 0) {
            pre_metrics = all_metrics[i];
        }
                
    }

    print_bodys(opts, format_tick_times(metrics.header.time), dump_metrics, dump_metrics, metrics, pre_metrics, what, dump_top10);

    print_headers(opts, what);

    std::cout << "\r\n" << std::endl;
}

void show_oneday_metrics_by_opts(const ProgramOptions& opts,  DailyMetrics& metrics, std::vector<DailyMetrics>& all_metrics, DailyMetrics& pre_metrics) {
    
    for (auto flag_ptr : flags) {
        if (opts.*flag_ptr) {
            ProgramOptions this_opts{};
            this_opts.*flag_ptr = true; 
            print_tseq(this_opts, metrics, all_metrics, pre_metrics);
        }
    }
}

void show_metrics_by_opts(const ProgramOptions& opts, const std::vector<DayOutputMetrics>& out_vector) {

    ProgramOptions opts_template = opts;

    for (auto flag_ptr : flags) {
        opts_template.*flag_ptr = false;
    }



    
    for (auto flag_ptr : flags) {
        if (opts.*flag_ptr) {
            ProgramOptions this_opts = opts_template;
            this_opts.*flag_ptr = true; 
            print_metrics(this_opts, out_vector);
        }
    }
}

void handle_tseq_mode(const ProgramOptions& opts, const std::vector<std::string>& files_to_process) {
    if (files_to_process.empty()) {
        return;
    }

    DailyMetrics_range_st range;
    DailyMetrics_range_st range_dump;
    
    range.tick_times = min_vector(opts.tseq);
    std::reverse(range.tick_times.begin(), range.tick_times.end());
    
    parse_tick_file_by_tseq(files_to_process[0], 0, range_dump);
    parse_tick_file_by_tseq(files_to_process[1], range_dump.metrics.closing_price, range);

    show_oneday_metrics_by_opts(opts, range.metrics, range.all_metrics, range_dump.metrics);

    return;
}

bool check_and_print_date_mismatches(const std::vector<std::string>& files, 
                                       const std::vector<DayOutputMetrics>& out_vector) {
    size_t check_size = std::min(files.size(), out_vector.size());
    bool has_mismatch = false;
    
    for (size_t i = 0; i < check_size; ++i) {
        std::string file_date = extract_date_from_filename(files[i]);
        if (file_date != out_vector[i].date_str) {
            if (!has_mismatch) {
                std::cout << "Date mismatch detected!" << std::endl;
                has_mismatch = true;
            }
            std::cout << "Index " << i 
                      << " | File: " << files[i] 
                      << " | File Date: " << file_date 
                      << " | Out Date: " << out_vector[i].date_str << std::endl;
        }
    }

    if (files.size() != out_vector.size()) {
        std::cout << "Container size mismatch! Files size: " << files.size() 
                  << ", Out vector size: " << out_vector.size() << std::endl;
        has_mismatch = true;
    }
    
    return has_mismatch;
}

int select_stock(std::vector<DayOutputMetrics>& out_vector, VectorStats& v_stats) {
    return signals_from_metrics(out_vector.size(), out_vector, v_stats);
}


int process_single_directory(const std::string& sub_dir_path, size_t show_limit, size_t pre_day, bool print_any_way, int topN, VectorStats& v_stats) {
    int hit = 0;
    int ret = 0;

    std::vector<std::string> files_to_process;
    std::vector<DayOutputMetrics> out_vector;

    ret = files_list(sub_dir_path, show_limit, pre_day, files_to_process);
    if (ret < 0){
        return ret;
    }

    files_to_metrics(files_to_process, out_vector); 

    if (files_to_process.size() == 0 || check_and_print_date_mismatches(files_to_process, out_vector)){
        std::cout << "impossible: " << sub_dir_path << ":" << files_to_process.size() << "-" << out_vector.size()  << std::endl;
        return 0;
    }

    std::reverse(out_vector.begin(), out_vector.end());
    std::reverse(files_to_process.begin(), files_to_process.end());

    const auto& file = files_to_process[0];

    metry_vector_summary(out_vector, v_stats, topN);
    v_stats.file = file;

    if (print_any_way){
        return 0;
    }

    hit = select_stock(out_vector, v_stats);

    return hit;
}


std::string getHitsSummary(const hits& h) {
    std::ostringstream oss;

   
    if (h.all_dir == 0) {
        return "all_dir is 0, cannot calculate ratios.";
    }

    double dir_ratio = (static_cast<double>(h.hit_dir) / h.all_dir) * 100.0;
    double rules_per_dir = static_cast<double>(h.hit_rules) / h.all_dir;

    oss << std::fixed << std::setprecision(2);
    
    oss << "HitD " << h.hit_dir << "/" << h.all_dir 
        << " (" << dir_ratio << "%), "
        << "HitR: " << rules_per_dir 
        << " (TotalR: " << h.hit_rules << ")";

    return oss.str();
}

double score_create(const VectorStats& s){

    double score =  s.a[0].all_price_netin_pct + s.a[0].all_will_netin_pct + s.a[0].strip_price_netin_pct + s.a[0].strip_will_netin_pct;

    return score;

}


void sort_vector_stats_by_price_fix(std::vector<VectorStats>& all_vector_stats) {
    std::sort(all_vector_stats.begin(), all_vector_stats.end(), 
        [](const VectorStats& a, const VectorStats& b) {
            double score_a = score_create(a);
            double score_b = score_create(b);
            return score_a > score_b; 
        });
}

void process_subdirectories(const std::string& data_dir_path, size_t show_limit, size_t pre_day, int topN) {
    hits hits_all;
    int hits_tmp = 0;
    std::vector<VectorStats> all_vector_stats;

    if (!fs::exists(data_dir_path) || !fs::is_directory(data_dir_path)) {
        std::cerr << "Invalid directory path: " << data_dir_path << std::endl;
        return;
    }

    for (const auto& entry : fs::directory_iterator(data_dir_path)) {
        hits_tmp = 0;
        if (entry.is_directory()) {
            std::string dir_name = entry.path().filename().string();

            if (dir_check_should_skip_directory(dir_name)) {
                continue;
            }

            

            VectorStats v_stats;

            hits_tmp = process_single_directory(entry.path().string(), show_limit, pre_day, false, topN, v_stats);
            if (hits_tmp < 0){
                continue;
            }

            hits_all.all_dir++;

            if (hits_tmp > 0 ){
                hits_all.hit_dir++;
                hits_all.hit_rules += hits_tmp;
                all_vector_stats.push_back(v_stats);
            }
        }
    }

    sort_vector_stats_by_price_fix(all_vector_stats);

    print__headers(getHitsSummary(hits_all), signal_table_cols);

    for (size_t i = 0; i < all_vector_stats.size(); ++i) {
        const auto& v_stats = all_vector_stats[i];
        
        print_signal(v_stats);
    }

    print__headers(getHitsSummary(hits_all), signal_table_cols);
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

std::string ETF_DIR = "/home/guoj/data/Table/";

void process_ETF_current_file(){

    std::string file_path = "/home/guoj/data/ALL/Table.txt";
    
    std::string dest_file = ETF_DIR + get_current_date_yyyymmdd() + "_table.txt";

    fs::path src_path(file_path);
    fs::path dest_path(dest_file);

    std::error_code ec;

    if (fs::exists(dest_path, ec)) {
       return ;
    }

    convert_gbk_to_utf8(src_path);

    fs::rename(src_path, dest_path, ec);
    if (ec) {
        fs::copy_file(src_path, dest_path, fs::copy_options::overwrite_existing, ec);
        if (!ec) {
            fs::remove(src_path, ec);
        } else {
            std::cerr << "Error moving file: " << ec.message() << src_path << ":" << dest_path<<std::endl;
        }
    }

    return ;
}

int  process_ETF(){
    int ret = 0;
    etfs pool;
    process_ETF_current_file();

    std::vector<std::string> files_to_process;

    ret = files_list(ETF_DIR, 0, 0, files_to_process);
    if (ret < 0){
        return ret;
    }

    files_to_etfs(files_to_process, pool);

    return 0;

}


int main(int argc, char* argv[]) {

    file2out_st file2out;

    files_list(FILE_BUFF, 0, 0, buffered_files);
    dir_map_code("/home/guoj/data", code_path_map);
    process_files_IN_ALL(buffered_files, code_path_map);

    if (parse_opt(argc, argv, opts) != 0){
        return 1;
    }

    if (opts.show_etf){
        process_ETF();
        return 0;
    }

    if (opts.check_Dir()){
        process_subdirectories(opts.data_dir_path, opts.show_limit, opts.pre_day, opts.tseq.cnt);
        return 0;
    }

    if (opts.lvmeng_dir_path.size()==0){
        return 0;
    }

    if (opts.show_static){
        VectorStats v_stats;
        process_single_directory(opts.lvmeng_dir_path, opts.show_limit, opts.pre_day, true, opts.tseq.cnt, v_stats);
        print_signal(v_stats);
        return 0;
    } 



    files_list(opts.lvmeng_dir_path, opts.show_limit, opts.pre_day, file2out.files_to_process);
    if (opts.show_sz){

        traverse_files_for_sz(file2out.files_to_process);

    }else if (opts.show_t != 0){

        handle_tseq_mode(opts, file2out.files_to_process);

    }else{

        files_to_metrics(file2out.files_to_process, file2out.out_vector);
        show_metrics_by_opts(opts, file2out.out_vector);
    }

    
    return 0;
}