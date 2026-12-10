#ifndef SHOW_H
#define SHOW_H
#include "opts.h"
#include "collect_stream.h"

enum class PrintWhat : uint8_t {
    TSEQ = 1,    // 买入
    DSEQ = 2
};

template<typename T>
void print_next_pos(const T& val, int& index, const std::vector<Col>& cols);
void print__headers(const std::string& title, const std::vector<Col>& cols) ;
void print_slim_price(const std::string& date_str, const DailyMetrics& metrics, const DailyMetrics& pre_metrics, RecordScale t, const std::vector<Col>& cols) ;
void print_slim_price_ratio(const std::string& date_str, const DailyMetrics& metrics, const DailyMetrics& pre_metrics, RecordScale t, const std::vector<Col>& cols);
void print_will(const std::string& date_str, const DailyMetrics& pre_metrics, const DailyMetrics& metrics, const std::vector<Col>& cols) ;
void print_price(const std::string& date_str, const DailyMetrics& pre_metrics, const DailyMetrics& metrics, const std::vector<Col>& cols);
void print_signal(const VectorStats& v_stats);
void print_all_data(const std::string& date_str,  
                    const DailyMetrics& am_metrics,
                    const DailyMetrics& middle_metrics, 
                    const DailyMetrics& metrics, 
                    const DailyMetrics& pre_metrics,
                    const std::vector<Col>& cols);

void print_header_info(const DayOutputMetrics& out, const DayOutputMetrics& pre_out);
std::string get_and_print_signals(const DayOutputMetrics& out) ;

void print_headers(const ProgramOptions& opts, PrintWhat what);

void print_bodys(const ProgramOptions& opts,  
                const std::string& date_str, 
                const DailyMetrics& am_metrics,
                const DailyMetrics& middle_metrics, 
                const DailyMetrics& metrics, 
                const DailyMetrics& pre_metrics,  PrintWhat what,  const Top_st& top10); 

void print_etf_data(const struct etf& abc,  const std::vector<Col>& cols);

void print_tseq_sz(const std::string& date, DailyMetrics& metrics, std::vector<DailyMetrics>& all_metrics);

#endif // SHOW_H