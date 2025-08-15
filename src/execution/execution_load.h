#pragma once

#include <sstream>
#include <chrono>
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"

class LoadExecutor : public AbstractExecutor {
private:
    TabMeta tab_;                   // 表的元数据
    RmFileHandle *fh_;              // 表的数据文件句柄
    std::string tab_name_;          // 表名称
    std::string path_;              // 源文件
    SmManager *sm_manager_;
    Context* context_;

public:
    LoadExecutor(SmManager *sm_manager,const std::string &path, const std::string &tab_name, Context *context) {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        context_ = context;
        path_ = path;
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        tab_ = sm_manager_->db_.get_table(tab_name_);

    };

std::unique_ptr<RmRecord> Next() override 
{
    //auto total_start = std::chrono::high_resolution_clock::now();
    double record_insert_time = 0.0;
    double index_insert_time = 0.0;
    double data_time =0.0;
    double tran_data_time = 0.0;
    // 打开CSV文件
    std::ifstream file_stream;
    file_stream.open(path_);
    if (!file_stream.is_open()) {
        throw UnixError();
    }

    // 跳过标题行
    std::string header_line;
    std::getline(file_stream, header_line);

    // 预先获取表信息，避免重复访问
    const auto& file_header = fh_->get_file_hdr();
    size_t record_size = file_header.record_size;
    
    // 预分配一些容器的容量
    std::vector<std::pair<RmRecord, Rid>> batch_records;
    batch_records.reserve(5000); // 根据需要调整批次大小
    std::vector<std::string> csv_row_data;
    csv_row_data.reserve(tab_.cols.size()); // 预分配容量
    // 逐行处理数据
    std::string data_line;
    size_t batch_count = 0;
    const size_t BATCH_SIZE = 5000; // 批量处理大小

    while (std::getline(file_stream, data_line)) 
    {
        //auto data_start = std::chrono::high_resolution_clock::now();
                
        std::stringstream line_stream(data_line);
        std::string cell_value;
        
        while (std::getline(line_stream, cell_value, ',')) 
            csv_row_data.push_back(cell_value);
        //auto data_end = std::chrono::high_resolution_clock::now();
        //data_time += std::chrono::duration<double, std::milli>(data_end - data_start).count();

        //auto tran_data_start = std::chrono::high_resolution_clock::now();
        // 将字符串值转换为对应的数据库值
        std::vector<Value> record_values;
        record_values.reserve(csv_row_data.size());
        
        for (size_t col_index = 0; col_index < csv_row_data.size(); col_index++) 
        {
            const auto &column_meta = tab_.cols[col_index];
            const auto &raw_value = csv_row_data[col_index];
            
            Value db_value;
            switch (column_meta.type) 
            {
                case ColType::TYPE_INT:
                    db_value.set_int(std::stoi(raw_value));
                    break;
                case ColType::TYPE_FLOAT:
                    db_value.set_float(std::stof(raw_value));
                    break;
                case ColType::TYPE_STRING:
                    db_value.set_str(raw_value);
                    break;
                case ColType::TYPE_DATETIME:
                    db_value.set_str(raw_value);
                    break;
            }
            
            db_value.init_raw(column_meta.len);
            record_values.push_back(db_value);
        }

        // 创建记录
        RmRecord rec(record_size);
        for (size_t i = 0; i < record_values.size(); i++) 
        {
            const auto &col_meta = tab_.cols[i];
            memcpy(rec.data + col_meta.offset, record_values[i].raw->data, col_meta.len);
        }
        //auto tran_data_end = std::chrono::high_resolution_clock::now();
        //tran_data_time += std::chrono::duration<double, std::milli>(tran_data_end - tran_data_start).count();

        //auto record_start = std::chrono::high_resolution_clock::now();
        // 插入记录到文件中
        auto rid = fh_->insert_record(rec.data, context_);
        //auto record_end = std::chrono::high_resolution_clock::now();
        //record_insert_time += std::chrono::duration<double, std::milli>(record_end - record_start).count();
        batch_records.emplace_back(std::move(rec), rid);
        batch_count++;

        // 批量处理索引更新
        if (batch_count >= BATCH_SIZE) {
            //auto index_start = std::chrono::high_resolution_clock::now();
            update_indexes_batch(batch_records);
            //auto index_end = std::chrono::high_resolution_clock::now();
            //index_insert_time += std::chrono::duration<double, std::milli>(index_end - index_start).count();
            batch_records.clear();
            batch_count = 0;
        }
        csv_row_data.clear();
    }
    
    // 处理剩余记录
    if (!batch_records.empty()) {
        //auto index_start = std::chrono::high_resolution_clock::now();
        update_indexes_batch(batch_records);
        //auto index_end = std::chrono::high_resolution_clock::now();
        //index_insert_time += std::chrono::duration<double, std::milli>(index_end - index_start).count();
    }
    file_stream.close();
    //auto total_end = std::chrono::high_resolution_clock::now();
    //double total_time = std::chrono::duration<double, std::milli>(total_end - total_start).count();
    //std::cout << "Load操作统计:" << std::endl;
    //std::cout << "  总耗时: " << total_time << " ms" << std::endl;
    //std::cout << "  读取数据耗时: " << data_time << " ms" << std::endl;
    //std::cout << "  处理数据耗时: " << tran_data_time << " ms" << std::endl;
    //std::cout << "  记录插入耗时: " << record_insert_time << " ms" << std::endl;
    //std::cout << "  索引插入耗时: " << index_insert_time << " ms" << std::endl;
    //std::cout << "  其他操作耗时: " << (total_time - record_insert_time - index_insert_time) << " ms" << std::endl;
    return nullptr;
}

// 新增的批量索引更新方法
void update_indexes_batch(std::vector<std::pair<RmRecord, Rid>>& batch_records) {
    for (auto &index_meta : tab_.indexes) {
        auto ih = sm_manager_->ihs_.at(
            sm_manager_->get_ix_manager()->get_index_name(tab_name_, index_meta.cols)
        ).get();
        
        // 预先计算索引列信息
        std::vector<size_t> column_offsets;
        column_offsets.reserve(index_meta.col_num);
        for (size_t i = 0; i < index_meta.col_num; ++i) {
            column_offsets.push_back(tab_.get_col(index_meta.cols[i].name)->offset);
        }
        
        char* index_key = new char[index_meta.col_tot_len];
        
        for (auto& [rec, rid] : batch_records) {
            for (size_t i = 0; i < index_meta.col_num; ++i) {
                memcpy(index_key + index_meta.cols[i].offset, 
                       rec.data + column_offsets[i], 
                       index_meta.cols[i].len);
            }
            
            // try {
                ih->insert_entry(index_key, rid, context_->txn_ ,false);
            // } catch (IndexEntryExistsError& e) {
            //     // 处理重复键错误
            //     fh_->delete_record(rid, context_);
            //     context_->txn_->set_state(TransactionState::ABORTED);
            //     delete[] index_key;
            //     throw TransactionAbortException(context_->txn_->get_transaction_id(),
            //                                     AbortReason::UNIQUE_CHECK);
            // }
        }
        
        delete[] index_key;
    }
    
    // 批量记录日志和写操作
    for (auto& [rec, rid] : batch_records) {
        auto write_record = new WriteRecord(WType::INSERT_TUPLE, tab_.name, rid, rec);
        context_->txn_->append_write_record(write_record);
        
        InsertLogRecord log_record(context_->txn_->get_transaction_id(), 
                                  context_->txn_->get_prev_lsn(), rec, rid, tab_name_);
        context_->log_mgr_->add_log_to_buffer(&log_record);
        context_->txn_->set_prev_lsn(log_record.lsn_);
    }
}

    Rid &rid() override { return _abstract_rid; }
};