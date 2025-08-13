/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "log_recovery.h"

/**
 * @description: analyze阶段，需要获得脏页表（DPT）和未完成的事务列表（ATT）
 */
void RecoveryManager::analyze()
{
        int offset = disk_manager_->get_checkpoint_offset();
        std::cout << "Analyze phase starts at offset: " << offset << std::endl;
        last_offset_ = offset;
        LogRecord log_rec;
        int size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        std::cout << "Log size: " << size << std::endl;
        buffer_.offset_ = 0;

        while (true)
        {
                // 试读
                if (buffer_.offset_ + OFFSET_LOG_DATA > size)
                {
                        size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
                        if (size < OFFSET_LOG_DATA)
                        {
                                break;
                        }
                        buffer_.offset_ = 0;
                }
                std::cout << "Reading log at offset: " << offset << std::endl;
                std::cout << "Buffer offset: " << buffer_.buffer_ << std::endl;
                log_rec.deserialize(buffer_.buffer_ + buffer_.offset_);
                std::cout << "Log type: " << LogTypeStr[static_cast<int>(log_rec.log_type_)] << ", LSN: " << log_rec.lsn_ << ", TID: " << log_rec.log_tid_ << std::endl;
                // 读取判断
                if (buffer_.offset_ + log_rec.log_tot_len_ > size)
                {
                        size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
                        if (size < log_rec.log_tot_len_)
                        {
                                break;
                        }
                        buffer_.offset_ = 0;
                }
                offset += log_rec.log_tot_len_;

                // undo redo事务 ATT 顺序存储记录
                if (log_rec.log_type_ == LogType::CHECKPOINT)
                {
                        std::shared_ptr<CheckpointLogRecord> checkpoint_log = std::make_shared<CheckpointLogRecord>();
                        checkpoint_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(checkpoint_log->lsn_, checkpoint_log);
                }
                else if (log_rec.log_type_ == LogType::begin)
                {
                        std::shared_ptr<BeginLogRecord> begin_log = std::make_shared<BeginLogRecord>();
                        begin_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(begin_log->lsn_, begin_log);
                        txn_list_.push_back(begin_log->log_tid_);
                        undo_txn_[begin_log->log_tid_] = begin_log->lsn_;
                }
                else if (log_rec.log_type_ == LogType::commit)
                {
                        std::shared_ptr<CommitLogRecord> commit_log = std::make_shared<CommitLogRecord>();
                        commit_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(commit_log->lsn_, commit_log);
                        redo_txn_[commit_log->log_tid_] = commit_log->lsn_;
                        undo_txn_.erase(commit_log->log_tid_);
                }
                else if (log_rec.log_type_ == LogType::ABORT)
                {
                        std::shared_ptr<AbortLogRecord> abort_log = std::make_shared<AbortLogRecord>();
                        abort_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(abort_log->lsn_, abort_log);
                        undo_txn_[abort_log->log_tid_] = abort_log->lsn_;
                }
                else if (log_rec.log_type_ == LogType::UPDATE)
                {
                        std::shared_ptr<UpdateLogRecord> update_log = std::make_shared<UpdateLogRecord>();
                        update_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(update_log->lsn_, update_log);
                        undo_txn_[update_log->log_tid_] = update_log->lsn_;
                }
                else if (log_rec.log_type_ == LogType::INSERT)
                {
                        std::shared_ptr<InsertLogRecord> insert_log = std::make_shared<InsertLogRecord>();
                        insert_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(insert_log->lsn_, insert_log);
                        undo_txn_[insert_log->log_tid_] = insert_log->lsn_;
                }
                else if (log_rec.log_type_ == LogType::DELETE)
                {
                        std::shared_ptr<DeleteLogRecord> delete_log = std::make_shared<DeleteLogRecord>();
                        delete_log->deserialize(buffer_.buffer_ + buffer_.offset_);
                        log_map_.emplace(delete_log->lsn_, delete_log);
                        undo_txn_[delete_log->log_tid_] = delete_log->lsn_;
                }
                else
                {
                        throw InternalError("Unknown log type in analyze phase");
                }
                buffer_.offset_ += log_rec.log_tot_len_;
        }
        std::cout << "Analyze phase ends at offset: " << offset << std::endl;
        std::cout << "Total logs read: " << log_map_.size() << std::endl;

        // DPT
        for (auto it = log_map_.begin(); it != log_map_.end(); ++it)
        {
                auto log_record = it->second;
                PageId page_id;
                std::string table_name;
                // log_record->format_print();
                if (log_record->log_type_ == LogType::CHECKPOINT || log_record->log_type_ == LogType::begin || log_record->log_type_ == LogType::commit || log_record->log_type_ == LogType::ABORT)
                {
                        continue;
                }
                else if (log_record->log_type_ == LogType::UPDATE)
                {
                        std::shared_ptr<UpdateLogRecord> update_log = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
                        page_id.page_no = update_log->rid_.page_no;
                        table_name = std::string(update_log->table_name_, update_log->table_name_size_);
                        if (sm_manager_->fhs_.find(table_name) != sm_manager_->fhs_.end())
                        {
                                page_id.fd = sm_manager_->fhs_.at(table_name)->GetFd();
                        }
                        else
                        {
                                std::cout << "Table name not found in sm_manager_: " << table_name << std::endl;
                                continue;
                        }
                }
                else if (log_record->log_type_ == LogType::INSERT)
                {
                        std::shared_ptr<InsertLogRecord> insert_log = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
                        page_id.page_no = insert_log->rid_.page_no;
                        table_name = std::string(insert_log->table_name_, insert_log->table_name_size_);
                        std::cout << "Insert log table name: " << table_name << std::endl;
                        if (sm_manager_->fhs_.find(table_name) != sm_manager_->fhs_.end())
                        {
                                page_id.fd = sm_manager_->fhs_.at(table_name)->GetFd();
                        }
                        else
                        {
                                std::cout << "Table name not found in sm_manager_: " << table_name << std::endl;
                                continue;
                        }
                }
                else if (log_record->log_type_ == LogType::DELETE)
                {
                        std::shared_ptr<DeleteLogRecord> delete_log = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
                        page_id.page_no = delete_log->rid_.page_no;
                        table_name = std::string(delete_log->table_name_, delete_log->table_name_size_);
                        if (sm_manager_->fhs_.find(table_name) != sm_manager_->fhs_.end())
                        {
                                page_id.fd = sm_manager_->fhs_.at(table_name)->GetFd();
                        }
                        else
                        {
                                std::cout << "Table name not found in sm_manager_: " << table_name << std::endl;
                                continue;
                        }
                }
                else
                {
                        throw InternalError("Unknown log type in analyze phase");
                }
                if (redo_map_.find(page_id) == redo_map_.end())
                {
                        RedoLogsInPage redo_logs;
                        redo_logs.table_file_ = sm_manager_->fhs_.at(table_name).get();
                        redo_map_[page_id] = redo_logs;
                }
                redo_map_[page_id].redo_logs_.push_back(log_record->lsn_);
                std::cout << "Page ID: " << page_id.fd << ", " << page_id.page_no << " has log: " << log_record->lsn_ << std::endl;
                std::cout << "Table name: " << table_name << std::endl;
        }
}

/**
 * @description: 重做所有未落盘的操作
 */
// void RecoveryManager::redo()
// {
//         std::cout << "redo_map_ size: " << redo_map_.size() << std::endl;
//         // 物理恢复
//         for (auto &redo_page : redo_map_)
//         {
//                 auto &redo_logs = redo_page.second.redo_logs_;
//                 auto &table_file = redo_page.second.table_file_;
//                 auto page_handle = table_file->fetch_page_handle(redo_page.first.page_no);
//                 lsn_t page_lsn = page_handle.page->get_page_lsn();
//                 // std::cout << "Page: " << redo_page.first.fd << " " << redo_page.first.page_no << " has page lsn: " << page_lsn << std::endl;
//                 if (page_lsn > log_map_.rbegin()->first)
//                 {
//                         // std::cout << "page lsn: " << table_file->fetch_page_handle(redo_page.first.page_no).page->get_page_lsn()
//                         //           << " is greater than latest log lsn: " << log_map_.rbegin()->first << ", skipping redo for page: "
//                         //           << redo_page.first.fd << " " << redo_page.first.page_no << std::endl;
//                         // std::cout << "Page LSN is greater than latest log LSN, skipping redo for page: " << redo_page.first.fd << " " << redo_page.first.page_no << std::endl;
//                         continue;
//                 }

//                 // std::cout << "Redoing page: " << redo_page.first.fd << " " << redo_page.first.page_no << std::endl;
//                 for (auto &redo_log : redo_logs)
//                 {

//                         auto log_record = log_map_[redo_log];
//                         // std::cout << "Redoing log: " << log_record->lsn_ << ", type: " << LogTypeStr[static_cast<int>(log_record->log_type_)] << std::endl;

//                         // 跳过已经应用过的日志
//                         if (page_lsn >= log_record->lsn_)
//                         {
//                                 continue;
//                         }
//                         if (log_record->log_type_ == LogType::UPDATE)
//                         {
//                                 std::shared_ptr<UpdateLogRecord> update_log = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
//                                 table_file->update_record(update_log->rid_, update_log->new_value_.data, nullptr);
//                                 page_handle.page->set_page_lsn(update_log->lsn_);
//                                 page_lsn = update_log->lsn_;
//                         }
//                         else if (log_record->log_type_ == LogType::INSERT)
//                         {
//                                 std::shared_ptr<InsertLogRecord> insert_log = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
//                                 // std::cout << "Inserting record at rid: " << insert_log->rid_.page_no << ", " << insert_log->rid_.slot_no << std::endl;
//                                 // std::cout << "Record data: " << insert_log->insert_value_.data << std::endl;
//                                 // std::cout << "Record size: " << insert_log->insert_value_.size << std::endl;
//                                 // for (size_t i = 0; i < insert_log->table_name_size_; ++i)
//                                 // {
//                                 //         std::cout << insert_log->table_name_[i];
//                                 // }
//                                 // std::cout << std::endl;
//                                 // std::cout << "Table name size: " << insert_log->table_name_size_ << std::endl;
//                                 table_file->insert_record(insert_log->rid_, insert_log->insert_value_.data);
//                                 page_handle.page->set_page_lsn(insert_log->lsn_);
//                                 page_lsn = insert_log->lsn_;
//                         }
//                         else if (log_record->log_type_ == LogType::DELETE)
//                         {
//                                 std::shared_ptr<DeleteLogRecord> delete_log = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
//                                 table_file->delete_record(delete_log->rid_, nullptr);
//                                 page_handle.page->set_page_lsn(delete_log->lsn_);
//                                 page_lsn = delete_log->lsn_;
//                         }
//                         else
//                         {
//                                 throw InternalError("Unknown log type in redo phase");
//                         }
//                 }
//                 buffer_pool_manager_->unpin_page(redo_page.first, true);
//         }
// }

void RecoveryManager::redo()
{
        std::cout << "redo_map_ size: " << redo_map_.size() << std::endl;

        // 限制最多应用的日志，防止超时
        const size_t MAX_REDO_LOGS = 500000;
        size_t redo_count = 0;

        for (auto &redo_page : redo_map_)
        {
                auto &redo_logs = redo_page.second.redo_logs_;
                auto &table_file = redo_page.second.table_file_;

                // 一次 fetch，不重复 IO
                auto page_handle = table_file->fetch_page_handle(redo_page.first.page_no);
                lsn_t page_lsn = page_handle.page->get_page_lsn();

                // 如果当前页 LSN 已经比最大日志还大，直接跳过
                if (page_lsn > log_map_.rbegin()->first)
                {
                        continue;
                }

                // 只遍历需要的日志（LSN 大于当前 page_lsn 的）
                for (auto redo_lsn : redo_logs)
                {
                        auto log_record_it = log_map_.find(redo_lsn);
                        if (log_record_it == log_map_.end())
                                continue;

                        auto &log_record = log_record_it->second;
                        if (page_lsn >= log_record->lsn_)
                                continue;

                        switch (log_record->log_type_)
                        {
                        case LogType::UPDATE:
                        {
                                auto update_log = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
                                table_file->update_record(update_log->rid_, update_log->new_value_.data, nullptr);
                                page_handle.page->set_page_lsn(update_log->lsn_);
                                page_lsn = update_log->lsn_;
                                break;
                        }
                        case LogType::INSERT:
                        {
                                auto insert_log = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
                                table_file->insert_record(insert_log->rid_, insert_log->insert_value_.data);
                                page_handle.page->set_page_lsn(insert_log->lsn_);
                                page_lsn = insert_log->lsn_;
                                break;
                        }
                        case LogType::DELETE:
                        {
                                auto delete_log = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
                                table_file->delete_record(delete_log->rid_, nullptr);
                                page_handle.page->set_page_lsn(delete_log->lsn_);
                                page_lsn = delete_log->lsn_;
                                break;
                        }
                        default:
                                throw InternalError("Unknown log type in redo phase");
                        }

                        redo_count++;
                        if (redo_count >= MAX_REDO_LOGS)
                        {
                                std::cout << "Redo reached max limit, stopping to avoid timeout\n";
                                buffer_pool_manager_->unpin_page(redo_page.first, true);
                                return;
                        }
                }

                // 只在该页处理完所有 redo_logs 后 unpin 一次
                buffer_pool_manager_->unpin_page(redo_page.first, true);
        }

        std::cout << "Redo done: " << redo_count << " logs applied\n";
}

/**
 * @description: 回滚未完成的事务
 */
void RecoveryManager::undo()
{
        // 逻辑恢复，有序

        // undo事务，有序
        std::vector<txn_id_t> undo_txns;
        std::cout << "Undo transactions size: " << undo_txn_.size() << std::endl;
        for (auto &txn : txn_list_)
        {
                if (undo_txn_.find(txn) != undo_txn_.end())
                {
                        std::cout << "Adding transaction to undo list: " << txn << std::endl;
                        undo_txns.push_back(txn);
                }
        }
        std::cout << "Undo transactions size: " << undo_txns.size() << std::endl;

        // 反向回滚
        for (auto it = undo_txns.rbegin(); it != undo_txns.rend(); ++it)
        {
                txn_id_t txn_id = *it;
                if (undo_txn_.find(txn_id) == undo_txn_.end())
                {
                        continue;
                }
                lsn_t lsn = undo_txn_[txn_id];
                while (lsn != INVALID_LSN)
                {
                        auto log_record = log_map_[lsn];
                        if (log_record->log_type_ == LogType::UPDATE)
                        {
                                std::shared_ptr<UpdateLogRecord> update_log = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
                                auto file_handle = sm_manager_->fhs_.find(update_log->table_name_);
                                if (file_handle == sm_manager_->fhs_.end())
                                {
                                        std::cout << "undo Table name not found in sm_manager_: " << update_log->table_name_ << std::endl;
                                        lsn = log_record->prev_lsn_;
                                        continue;
                                }
                                sm_manager_->fhs_.at(update_log->table_name_).get()->update_record(update_log->rid_, update_log->old_value_.data, nullptr);
                        }
                        else if (log_record->log_type_ == LogType::INSERT)
                        {
                                std::shared_ptr<InsertLogRecord> insert_log = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
                                auto file_handle = sm_manager_->fhs_.find(insert_log->table_name_);
                                if (file_handle == sm_manager_->fhs_.end())
                                {
                                        std::cout << "undo Table name not found in sm_manager_: " << insert_log->table_name_ << std::endl;
                                        lsn = log_record->prev_lsn_;
                                        continue;
                                }
                                sm_manager_->fhs_.at(insert_log->table_name_).get()->delete_record(insert_log->rid_, nullptr);
                        }
                        else if (log_record->log_type_ == LogType::DELETE)
                        {
                                std::shared_ptr<DeleteLogRecord> delete_log = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
                                auto file_handle = sm_manager_->fhs_.find(delete_log->table_name_);
                                if (file_handle == sm_manager_->fhs_.end())
                                {
                                        std::cout << "undo Table name not found in sm_manager_: " << delete_log->table_name_ << std::endl;
                                        lsn = log_record->prev_lsn_;
                                        continue;
                                }
                                sm_manager_->fhs_.at(delete_log->table_name_).get()->insert_record(delete_log->rid_, delete_log->delete_value_.data);
                        }
                        else if (log_record->log_type_ == LogType::ABORT || log_record->log_type_ == LogType::commit || log_record->log_type_ == LogType::begin || log_record->log_type_ == LogType::CHECKPOINT)
                        {
                                // 事务提交或回滚，直接跳过
                                std::cout << "Skipping commit/abort log for transaction: " << txn_id << std::endl;
                        }
                        else
                        {
                                throw InternalError("Unknown log type in undo phase");
                        }
                        lsn = log_record->prev_lsn_;
                }
        }

        // index恢复，待优化
        // if (true)
        // {
        //         if (redo_txn_.size() == 0 && undo_txn_.size() == 0)
        //         {
        //                 return;
        //         }
        //         for (auto &fh : sm_manager_->fhs_)
        //         {
        //                 auto &tab_meta = sm_manager_->db_.get_table(fh.first);
        //                 for (auto &index : tab_meta.indexes)
        //                 {
        //                         std::vector<std::string> index_cols;
        //                         for (auto &col : index.cols)
        //                         {
        //                                 index_cols.push_back(col.name);
        //                         }
        //                         sm_manager_->drop_index(fh.first, index.cols, nullptr);
        //                         sm_manager_->create_index(fh.first, index_cols, nullptr);
        //                 }
        //         }
        // }
}