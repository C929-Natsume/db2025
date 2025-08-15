//
// Created by Pepephant on 2024/7/29.
//

#pragma once

#include <sstream>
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
    TransactionManager *txn_mgr_;
    Context* context_;

public:
    LoadExecutor(SmManager *sm_manager,TransactionManager *txn_manager, const std::string &path, const std::string &tab_name, Context *context) {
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
        std::cout << "进入load执行器" << std::endl;
        // 打开CSV文件
        std::ifstream file_stream;
        file_stream.open(path_);
        if (!file_stream.is_open()) {
            throw UnixError();
        }

        // 跳过标题行
        std::string header_line;
        std::getline(file_stream, header_line);

        // 逐行处理数据
        std::string data_line;
        while (std::getline(file_stream, data_line)) 
        {
            std::cout << "处理数据行: " << std::endl;
            // 解析CSV行数据
            std::vector<std::string> csv_row_data;
            std::stringstream line_stream(data_line);
            std::string cell_value;
            
            while (std::getline(line_stream, cell_value, ',')) 
                csv_row_data.push_back(cell_value);

            // 将字符串值转换为对应的数据库值
            std::vector<Value> record_values;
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

            std::cout << "处理数据行完成" << std::endl;
            std::cout<< "准备插入数据行" << std::endl;
            // 创建记录并插入到表中
            RmRecord rec(fh_->get_file_hdr().record_size);
            for (size_t i = 0; i < record_values.size(); i++) 
            {
                const auto &col_meta = tab_.cols[i];
                memcpy(rec.data + col_meta.offset, record_values[i].raw->data, col_meta.len);
            }

            // 插入记录到文件中
            auto rid = fh_->insert_record(rec.data, context_);
            
            // 更新所有相关索引
            for (const auto &index_meta : tab_.indexes) 
            {
                auto ih_ = sm_manager_->ihs_.at(
                    sm_manager_->get_ix_manager()->get_index_name(tab_name_, index_meta.cols)
                ).get();
                
                char *index_key = new char[index_meta.col_tot_len];
                for (size_t i = 0; i < index_meta.col_num; ++i) 
                {
                    auto column_offset = tab_.get_col(index_meta.cols[i].name)->offset;
                    memcpy(index_key + index_meta.cols[i].offset, 
                           rec.data + column_offset, 
                           index_meta.cols[i].len);
                }
                
                try {
                    ih_->insert_entry(index_key, rid, context_->txn_);
                } catch (IndexEntryExistsError& e) {
                    fh_->delete_record(rid, context_);
                    context_->txn_->set_state(TransactionState::ABORTED);
                    throw TransactionAbortException(context_->txn_->get_transaction_id(),
                                                    AbortReason::UNIQUE_CHECK);
                }
                
                delete[] index_key;
            }

            // // 初始化新插入记录的TupleMeta
            // TupleMeta inserted_record_meta;
            // inserted_record_meta.ts_ = TXN_START_ID + context_->txn_->get_transaction_id(); // 设置为事务ID
            // inserted_record_meta.is_deleted_ = false; // 新插入的记录未被删除
            // inserted_record_meta.is_inserting_ = true;
            // sm_manager_->db_.SetTupleMeta(rid, inserted_record_meta);

            // txn_mgr_->UpdateVersionLink(rid, std::nullopt);

            // 记录写操作
            auto write_record = new WriteRecord(WType::INSERT_TUPLE, tab_.name, rid, rec);
            context_->txn_->append_write_record(write_record);
            // 记录日志
            InsertLogRecord log_record(context_->txn_->get_transaction_id(), context_->txn_->get_prev_lsn(), rec, rid, tab_name_);
            context_->log_mgr_->add_log_to_buffer(&log_record);
            context_->txn_->set_prev_lsn(log_record.lsn_);
        }

        file_stream.close();
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};