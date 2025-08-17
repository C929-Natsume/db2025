#pragma once

#include <sstream>
#include <chrono>
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"

class LoadExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;          // 表的元数据
    RmFileHandle *fh_;     // 表的数据文件句柄
    std::string tab_name_; // 表名称
    std::string path_;     // 源文件
    SmManager *sm_manager_;
    TransactionManager *txn_mgr_;
    Context* context_;

public:
    LoadExecutor(SmManager *sm_manager,TransactionManager* txn_manager,const std::string &path, const std::string &tab_name, Context *context)
    {
        sm_manager_ = sm_manager;
        txn_mgr_ = txn_manager;
        tab_name_ = tab_name;
        context_ = context;
        path_ = path;
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        tab_ = sm_manager_->db_.get_table(tab_name_);
    };

    std::unique_ptr<RmRecord> Next() override
    {
        auto total_start = std::chrono::high_resolution_clock::now();
        double record_insert_time = 0.0;
        double index_insert_time = 0.0;
        double data_time = 0.0;
        double tran_data_time = 0.0;
        double file_read_time = 0.0;
        double clear_time = 0.0;
        double file_close_time = 0.0;
        auto file_read_start = std::chrono::high_resolution_clock::now();
        // 打开CSV文件
        std::ifstream file_stream;
        file_stream.open(path_);
        if (!file_stream.is_open())
        {
            throw UnixError();
        }

        // 跳过标题行
        std::string data_line;
        std::getline(file_stream, data_line);

        // 预先获取表信息，避免重复访问
        const auto &file_header = fh_->get_file_hdr();
        size_t record_size = file_header.record_size;
        const size_t BATCH_SIZE = 5000; // 批量处理大小
        // 预分配一些容器的容量
        std::vector<char *> record_bufs;
        record_bufs.reserve(BATCH_SIZE);

        std::vector<RmRecord> records;
        records.reserve(BATCH_SIZE);

        std::vector<std::string> csv_row_data;
        csv_row_data.reserve(tab_.cols.size()); // 预分配容量
        // 逐行处理数据
        size_t batch_count = 0;
        auto file_read_end = std::chrono::high_resolution_clock::now();
        file_read_time = std::chrono::duration<double, std::milli>(file_read_end - file_read_start).count();

        while (std::getline(file_stream, data_line))
        {
            auto data_start = std::chrono::high_resolution_clock::now();
            std::stringstream line_stream(data_line);
            std::string cell_value;

            while (std::getline(line_stream, cell_value, ','))
                csv_row_data.push_back(cell_value);
            auto data_end = std::chrono::high_resolution_clock::now();
            data_time += std::chrono::duration<double, std::milli>(data_end - data_start).count();

            auto tran_data_start = std::chrono::high_resolution_clock::now();
            // 将字符串值转换为对应的数据库值
            std::vector<Value> record_values;
            record_values.reserve(csv_row_data.size());

            for (size_t col_index = 0; col_index < csv_row_data.size(); col_index++)
            {
                const auto &column_meta = tab_.cols[col_index];
                const auto &raw_value = csv_row_data[col_index];

                Value db_value;
                // switch (column_meta.type)
                // {
                //     case ColType::TYPE_INT:
                //         db_value.set_int(std::stoi(raw_value));
                //         break;
                //     case ColType::TYPE_FLOAT:
                //         db_value.set_float(std::stof(raw_value));
                //         break;
                //     case ColType::TYPE_STRING:
                //         db_value.set_str(raw_value);
                //         break;
                //     case ColType::TYPE_DATETIME:
                //         db_value.set_str(raw_value);
                //         break;
                // }
                if (column_meta.type == ColType::TYPE_INT)
                {
                    db_value.set_int(std::stoi(raw_value));
                }
                else if (column_meta.type == ColType::TYPE_FLOAT)
                {
                    db_value.set_float(std::stof(raw_value));
                }
                else if (column_meta.type == ColType::TYPE_STRING)
                {
                    db_value.set_str(raw_value);
                }
                else
                {
                    throw IncompatibleTypeError(coltype2str(column_meta.type), raw_value);
                }

                db_value.init_raw(column_meta.len);
                record_values.push_back(db_value);
            }

            // 创建记录
            records.emplace_back(record_size);
            RmRecord &rec = records.back();
            for (size_t i = 0; i < record_values.size(); i++)
            {
                const auto &col_meta = tab_.cols[i];
                memcpy(rec.data + col_meta.offset, record_values[i].raw->data, col_meta.len);
            }
            record_bufs.push_back(rec.data);
            auto tran_data_end = std::chrono::high_resolution_clock::now();
            tran_data_time += std::chrono::duration<double, std::milli>(tran_data_end - tran_data_start).count();

            // 批量处理
            if (record_bufs.size() >= BATCH_SIZE)
            {
                // 批量插入记录
                auto record_start = std::chrono::high_resolution_clock::now();
                auto rids = fh_->fast_insert_records(record_bufs, context_);
                auto record_end = std::chrono::high_resolution_clock::now();
                record_insert_time += std::chrono::duration<double, std::milli>(record_end - record_start).count();

                for(auto rid : rids)
                {
                    // 初始化新插入记录的TupleMeta
                    TupleMeta inserted_record_meta;
                    inserted_record_meta.ts_ = TXN_START_ID + context_->txn_->get_transaction_id(); // 设置为事务ID
                    inserted_record_meta.is_deleted_ = false; // 新插入的记录未被删除
                    inserted_record_meta.is_inserting_ = true;
                    sm_manager_->db_.SetTupleMeta(rid, inserted_record_meta);
                    txn_mgr_->UpdateVersionLink(rid, std::nullopt);
                }

                // 批量处理索引
                auto index_start = std::chrono::high_resolution_clock::now();
                update_indexes_batch(records, rids);
                auto index_end = std::chrono::high_resolution_clock::now();
                index_insert_time += std::chrono::duration<double, std::milli>(index_end - index_start).count();

                // 清空批次
                auto clear_start = std::chrono::high_resolution_clock::now();
                record_bufs.clear();
                records.clear();
                auto clear_end = std::chrono::high_resolution_clock::now();
                clear_time += std::chrono::duration<double, std::milli>(clear_end - clear_start).count();
            }
            auto clear_start = std::chrono::high_resolution_clock::now();
            csv_row_data.clear();
            auto clear_end = std::chrono::high_resolution_clock::now();
            clear_time += std::chrono::duration<double, std::milli>(clear_end - clear_start).count();
        }

        // 处理剩余记录
        if (!record_bufs.empty())
        {
            // 批量插入记录
            auto record_start = std::chrono::high_resolution_clock::now();
            auto rids = fh_->fast_insert_records(record_bufs, context_);
            auto record_end = std::chrono::high_resolution_clock::now();
            record_insert_time += std::chrono::duration<double, std::milli>(record_end - record_start).count();

            for(auto rid : rids)
            {
                // 初始化新插入记录的TupleMeta
                TupleMeta inserted_record_meta;
                inserted_record_meta.ts_ = TXN_START_ID + context_->txn_->get_transaction_id(); // 设置为事务ID
                inserted_record_meta.is_deleted_ = false; // 新插入的记录未被删除
                inserted_record_meta.is_inserting_ = true;
                sm_manager_->db_.SetTupleMeta(rid, inserted_record_meta);
                txn_mgr_->UpdateVersionLink(rid, std::nullopt);
            }

            // 批量处理索引
            auto index_start = std::chrono::high_resolution_clock::now();
            update_indexes_batch(records, rids);
            auto index_end = std::chrono::high_resolution_clock::now();
            index_insert_time += std::chrono::duration<double, std::milli>(index_end - index_start).count();
        }
        auto file_close_start = std::chrono::high_resolution_clock::now();
        file_stream.close();
        auto file_close_end = std::chrono::high_resolution_clock::now();
        file_close_time += std::chrono::duration<double, std::milli>(file_close_end - file_close_start).count();
        auto total_end = std::chrono::high_resolution_clock::now();
        double total_time = std::chrono::duration<double, std::milli>(total_end - total_start).count();
        std::cout << "Load操作统计:" << std::endl;
        std::cout << "  总耗时: " << total_time << " ms" << std::endl;
        std::cout << "  打开文件耗时: " << file_read_time << " ms" << std::endl;
        std::cout << "  读取数据耗时: " << data_time << " ms" << std::endl;
        std::cout << "  处理数据耗时: " << tran_data_time << " ms" << std::endl;
        std::cout << "  记录插入耗时: " << record_insert_time << " ms" << std::endl;
        std::cout << "  索引插入耗时: " << index_insert_time << " ms" << std::endl;
        std::cout << "  内存清理耗时 " << clear_time << " ms" << std::endl;
        std::cout << "  关闭文件耗时 " << file_close_time << " ms" << std::endl;
        return nullptr;
    }

    // 新增的批量索引更新方法
    void update_indexes_batch(std::vector<RmRecord> &records, std::vector<Rid> &rids)
    {
        for (auto &index_meta : tab_.indexes)
        {
            auto ih = sm_manager_->ihs_.at(
                                           sm_manager_->get_ix_manager()->get_index_name(tab_name_, index_meta.cols))
                          .get();

            // 预先计算索引列信息
            std::vector<size_t> column_offsets;
            column_offsets.reserve(index_meta.col_num);
            for (size_t i = 0; i < index_meta.col_num; ++i)
            {
                column_offsets.push_back(tab_.get_col(index_meta.cols[i].name)->offset);
            }

            char *index_key = new char[index_meta.col_tot_len];

            for (size_t j = 0; j < records.size(); j++)
            {
                auto &rec = records[j];
                auto &rid = rids[j];

                for (size_t i = 0; i < index_meta.col_num; ++i)
                {
                    memcpy(index_key + index_meta.cols[i].offset,
                           rec.data + column_offsets[i],
                           index_meta.cols[i].len);
                }

                // try {
                ih->insert_entry(index_key, rid, context_->txn_, false);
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
        for (size_t j = 0; j < records.size(); j++)
        {
            auto &rec = records[j];
            auto &rid = rids[j];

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