/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction_manager.h"
#include "record/rm_file_handle.h"
#include "system/sm_manager.h"

std::unordered_map<txn_id_t, Transaction *> TransactionManager::txn_map = {};

/**
 * @description: 事务的开始方法
 * @return {Transaction*} 开始事务的指针
 * @param {Transaction*} txn 事务指针，空指针代表需要创建新事务，否则开始已有事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
Transaction *TransactionManager::begin(Transaction *txn, LogManager *log_manager)
{
    std::cout << "开始新事务" << std::endl;
    // Todo:
    std::scoped_lock lock(latch_);
    // 1. 判断传入事务参数是否为空指针
    // 2. 如果为空指针，创建新事务
    if (txn == nullptr)
    {
        txn = new Transaction(next_txn_id_++);
    }
    // 3. 把开始事务加入到全局事务表中
    txn->set_start_ts(next_timestamp_++);

    txn->set_read_ts(last_commit_ts_.load());

    // 将事务添加到运行中的事务水印中
    running_txns_.AddTxn(txn->get_read_ts());

    txn_map.emplace(txn->get_transaction_id(), txn);

    // 日志记录开始事务
    BeginLogRecord *begin_log = new BeginLogRecord(txn->get_transaction_id());
    log_manager->add_log_to_buffer(begin_log);
    txn->set_prev_lsn(begin_log->lsn_);
    delete begin_log;

    std::cout << "新事务事务id为" << txn->get_transaction_id() << std::endl;
    std::cout << "事务开始时间戳为" << txn->get_start_ts() << std::endl;
    // 4. 返回当前事务指针
    return txn;
    // 如果需要支持MVCC请在上述过程中添加代码
}

/**
 * @description: 事务的提交方法
 * @param {Transaction*} txn 需要提交的事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
void TransactionManager::commit(Transaction *txn, LogManager *log_manager)
{
    std::cout << "准备进行事务" << txn->get_transaction_id() << "的提交" << std::endl;
    // Todo:
    // std::scoped_lock lock(latch_);
    if (txn == nullptr)
    {
        std::cout << "事务指针为空，无法提交" << std::endl;
        return;
    }
    auto commit_ts = next_timestamp_++;
    txn->set_commit_ts(commit_ts);

    // 更新最后提交时间戳
    auto expected_last_commit_ts = last_commit_ts_.load();
    std::cout << "当前最后提交时间戳: " << expected_last_commit_ts << std::endl;
    // 循环直到成功更新最后提交时间戳
    while (expected_last_commit_ts < commit_ts &&
           !last_commit_ts_.compare_exchange_weak(expected_last_commit_ts, commit_ts))
    {
    }
    std::cout << "更新最后提交时间戳为: " << commit_ts << std::endl;

    // 更新水印中的提交时间戳并移除该事务
    running_txns_.UpdateCommitTs(commit_ts);
    running_txns_.RemoveTxn(txn->get_read_ts());

    // MVCC支持：更新该事务所有撤销日志的时间戳为提交时间
    for (size_t i = 0; i < txn->GetUndoLogNum(); ++i)
    {
        UndoLog log = txn->GetUndoLog(i);
        // 如果时间戳是最大值，说明是未提交的事务的日志，需要更新为提交时间
        if (log.ts_ == 1000000000)
        {
            log.ts_ = commit_ts;
            txn->ModifyUndoLog(i, log);
        }
    }

    // 1. 如果存在未提交的写操作，提交所有的写操作
    auto w_recs = txn->get_write_set();
    while (w_recs->size() > 0)
    {
        auto rec = w_recs->back();
        w_recs->pop_back();
        delete rec;
    }

    // 2. 释放所有锁
    auto locks = txn->get_lock_set();
    for (auto &lock : *locks.get())
    {
        lock_manager_->unlock(txn, lock);
    }

    // 3. 释放事务相关资源，eg.锁集
    w_recs->clear();
    locks->clear();

    // 4. 把事务日志刷入磁盘中
    CommitLogRecord *commit_log = new CommitLogRecord(txn->get_transaction_id(), txn->get_prev_lsn());
    log_manager->add_log_to_buffer(commit_log);
    txn->set_prev_lsn(commit_log->lsn_);
    log_manager->flush_log_to_disk();
    delete commit_log;

    // 5. 更新事务状态
    txn->set_state(TransactionState::COMMITTED);

    std::cout << "事务" << txn->get_transaction_id() << "已提交" << std::endl;

    cv_.notify_all(); // 通知等待的checkpoint线程

    return;
    // 如果需要支持MVCC请在上述过程中添加代码
}

/**
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager)
{
    std::cout << "准备进行事务" << txn->get_transaction_id() << "的回滚" << std::endl;
    // Todo:
    // std::scoped_lock lock(latch_);
    if (txn == nullptr)
        return;

    // MVCC支持：从运行中的事务中移除
    running_txns_.RemoveTxn(txn->get_read_ts());

    // 1. 回滚所有写操作
    auto w_recs = txn->get_write_set();
    while (w_recs->size() > 0)
    {
        auto rec = w_recs->back();
        auto tab_name = rec->GetTableName();
        auto rid = rec->GetRid();
        auto context = std::make_shared<Context>(lock_manager_, log_manager, txn);
        auto tab_meta = sm_manager_->db_.get_table(tab_name);

        // 根据具体的写操作类型进行回滚处理
        if (rec->GetWriteType() == WType::INSERT_TUPLE)
        {
            // 恢复mvcc版本信息
            if (version_info_.find(rid.page_no) == version_info_.end())
            {
                std::cout << "发生错误，在回滚时找不到插入的版本信息！" << std::endl;
            }
            else
            {
                auto &page_info = version_info_[rid.page_no]->prev_version_;
                if (page_info.find(rid.slot_no) == page_info.end())
                {
                    std::cout << "发生错误，在回滚时找不到插入的槽位信息！" << std::endl;
                }
                else
                {
                    auto slot_version_undolink = page_info[rid.slot_no];
                    auto current_link = slot_version_undolink.prev_;
                    if (!current_link.IsValid())
                        std::cout << "恢复插入版本信息时发生错误，当前链表为空！" << std::endl;
                    else
                    {
                        auto undo_log_optional = GetUndoLogOptional(current_link);
                        if (!undo_log_optional.has_value())
                            std::cout << "错误！回滚时找不到对应的插入撤销日志！" << std::endl;
                        else
                        {
                            auto undo_log = *undo_log_optional;
                            auto next_undo_log_optional = GetUndoLogOptional(undo_log.prev_version_);
                            if (!next_undo_log_optional.has_value())
                            {
                                page_info.erase(rid.slot_no);
                                std::cout << "插入版本信息回滚成功" << std::endl;
                                std::cout << "第" << rid.page_no << "页" << rid.slot_no << "号slot已无版本信息" << std::endl;
                            }
                            else
                            {
                                page_info[rid.slot_no] = VersionUndoLink(undo_log.prev_version_);
                                std::cout << "插入版本信息回滚成功" << std::endl;
                            }
                        }
                    }
                }
            }
            auto del_rec = sm_manager_->fhs_.at(tab_name).get()->get_record(rid, context.get());
            // 删除索引
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_meta.name, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int i = 0; i < index.cols.size(); i++)
                {
                    memcpy(key + offset, del_rec->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->delete_entry(key, txn);
            }

            // 删除记录
            sm_manager_->fhs_.at(tab_name).get()->delete_record(rid, context.get());
            // 写日志
            DeleteLogRecord *delete_log = new DeleteLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), *del_rec.get(), rid, tab_name);
            log_manager->add_log_to_buffer(delete_log);
            txn->set_prev_lsn(delete_log->lsn_);
            delete delete_log;
        }
        else if (rec->GetWriteType() == WType::DELETE_TUPLE)
        {
            auto insert_rec = rec->GetRecord();

            // 恢复mvcc版本信息
            if (version_info_.find(rid.page_no) == version_info_.end())
            {
                std::cout << "发生错误，在回滚时找不到删除的版本信息！" << std::endl;
            }
            else
            {
                auto &page_info = version_info_[rid.page_no]->prev_version_;
                if (page_info.find(rid.slot_no) == page_info.end())
                {
                    std::cout << "发生错误，在回滚时找不到删除的槽位信息！" << std::endl;
                }
                else
                {
                    auto slot_version_undolink = page_info[rid.slot_no];
                    auto current_link = slot_version_undolink.prev_;
                    if (!current_link.IsValid())
                        std::cout << "恢复删除的版本信息时发生错误，当前链表为空！" << std::endl;
                    else
                    {
                        auto undo_log_optional = GetUndoLogOptional(current_link);
                        if (!undo_log_optional.has_value())
                            std::cout << "错误！回滚时找不到对应的删除撤销日志！" << std::endl;
                        else
                        {
                            auto undo_log = *undo_log_optional;
                            if (undo_log.is_deleted_ == true)
                            {
                                page_info[rid.slot_no] = VersionUndoLink(undo_log.prev_version_);
                                std::cout << "删除版本信息回滚成功" << std::endl;
                                std::cout << "现在第" << rid.page_no << "页的" << rid.slot_no << "号slot的undo_log属于事务" << page_info[rid.slot_no].prev_.prev_txn_ << "的第" << page_info[rid.slot_no].prev_.prev_log_idx_ << "条日志" << std::endl;
                            }
                            else
                                std::cout << "恢复版本信息时发生错误，当前版本应当为删除操作。" << std::endl;
                        }
                    }
                }
            }
            // 恢复记录
            // sm_manager_->fhs_.at(tab_name).get()->insert_record(rid, insert_rec.data);
            // 恢复索引
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int j = 0; j < index.col_num; j++)
                {
                    memcpy(key + offset, insert_rec.data + index.cols[j].offset, index.cols[j].len);
                    offset += index.cols[j].len;
                }
                if (!ih->unique_check(key, txn))
                    throw UniqueCheckError();
            }
            // Insert into record file
            std::cout << "ready to insert into record file" << std::endl;
            // Insert into index
            for (size_t i = 0; i < tab_meta.indexes.size(); ++i)
            {
                auto &index = tab_meta.indexes[i];
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char *key = new char[index.col_tot_len];
                int offset = 0;
                for (size_t i = 0; i < index.col_num; ++i)
                {
                    memcpy(key + offset, insert_rec.data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->insert_entry(key, rid, txn);
            }

            // 写日志
            InsertLogRecord *insert_log = new InsertLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), insert_rec, rid, tab_name);
            log_manager->add_log_to_buffer(insert_log);
            txn->set_prev_lsn(insert_log->lsn_);
            delete insert_log;
        }
        else if (rec->GetWriteType() == WType::UPDATE_TUPLE)
        {
            // 恢复mvcc版本信息
            if (version_info_.find(rid.page_no) == version_info_.end())
            {
                std::cout << "发生错误，在回滚时找不到更改前的版本信息！" << std::endl;
            }
            else
            {
                auto &page_info = version_info_[rid.page_no]->prev_version_;
                if (page_info.find(rid.slot_no) == page_info.end())
                {
                    std::cout << "发生错误，在回滚时找不到更改前的槽位信息！" << std::endl;
                }
                else
                {
                    auto slot_version_undolink = page_info[rid.slot_no];
                    auto current_link = slot_version_undolink.prev_;
                    if (!current_link.IsValid())
                        std::cout << "恢复更新版本信息时发生错误，当前链表为空！" << std::endl;
                    else
                    {
                        auto undo_log_optional = GetUndoLogOptional(current_link);
                        if (!undo_log_optional.has_value())
                            std::cout << "错误！回滚时找不到对应的更新撤销日志！" << std::endl;
                        else
                        {
                            auto undo_log = *undo_log_optional;
                            auto next_undo_log_optional = GetUndoLogOptional(undo_log.prev_version_);
                            if (!next_undo_log_optional.has_value())
                            {
                                std::cout << "错误！更新前版本信息丢失" << std::endl;
                            }
                            else
                            {
                                page_info[rid.slot_no] = VersionUndoLink(undo_log.prev_version_);
                                std::cout << "更新版本信息回滚成功" << std::endl;
                                std::cout << "现在第" << rid.page_no << "页的" << rid.slot_no << "号slot的undo_log属于事务" << page_info[rid.slot_no].prev_.prev_txn_ << "的第" << page_info[rid.slot_no].prev_.prev_log_idx_ << "条日志" << std::endl;
                            }
                        }
                    }
                }
            }
            auto old_rec = rec->GetRecord();
            auto new_rec = sm_manager_->fhs_.at(tab_name).get()->get_record(rid, context.get());
            // 复原索引
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char old_key[index.col_tot_len];
                char new_key[index.col_tot_len];
                int old_offset = 0;
                int new_offset = 0;
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(old_key + old_offset, (&old_rec)->data + index.cols[i].offset, index.cols[i].len);
                    old_offset += index.cols[i].len;
                }
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(new_key + new_offset, new_rec->data + index.cols[i].offset, index.cols[i].len);
                    new_offset += index.cols[i].len;
                }
                if (memcmp(new_key, old_key, index.col_tot_len) != 0)
                {
                    if (!ih->unique_check(old_key, txn))
                        throw UniqueCheckError();
                }
            }
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char old_key[index.col_tot_len];
                char new_key[index.col_tot_len];
                int old_offset = 0, new_offset = 0;
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(old_key + old_offset, (&old_rec)->data + index.cols[i].offset, index.cols[i].len);
                    old_offset += index.cols[i].len;
                }
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(new_key + new_offset, new_rec->data + index.cols[i].offset, index.cols[i].len);
                    new_offset += index.cols[i].len;
                }
                if (memcmp(new_key, old_key, index.col_tot_len) != 0)
                {
                    ih->delete_entry(new_key, txn);
                    ih->insert_entry(old_key, rid, txn);
                }
            }

            // 复原记录
            sm_manager_->fhs_.at(tab_name).get()->update_record(rid, old_rec.data, context.get());
            // 写日志
            UpdateLogRecord *update_log = new UpdateLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), old_rec, *new_rec.get(), rid, tab_name);
            log_manager->add_log_to_buffer(update_log);
            txn->set_prev_lsn(update_log->lsn_);
            delete update_log;
        }

        w_recs->pop_back();
        delete rec;
    }

    // 2. 释放所有锁
    auto locks = txn->get_lock_set();
    for (auto &lock : *locks.get())
    {
        lock_manager_->unlock(txn, lock);
    }

    // 3. 清空事务相关资源，eg.锁集
    w_recs->clear();
    locks->clear();

    // 4. 把事务日志刷入磁盘中
    AbortLogRecord *abort_log = new AbortLogRecord(txn->get_transaction_id(), txn->get_prev_lsn());
    log_manager->add_log_to_buffer(abort_log);
    txn->set_prev_lsn(abort_log->lsn_);
    log_manager->flush_log_to_disk();
    delete abort_log;

    // 5. 更新事务状态
    txn->set_state(TransactionState::ABORTED);

    // 如果需要支持MVCC请在上述过程中添加代码
    cv_.notify_all(); // 通知等待的checkpoint线程
}

timestamp_t TransactionManager::GetWatermark()
{
    return running_txns_.GetWatermark();
}

bool TransactionManager::UpdateUndoLink(Rid rid, std::optional<UndoLink> prev_link,
                                        std::function<bool(std::optional<UndoLink>)> &&check)
{
    // 获取页面版本信息
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
    if (version_info_.find(rid.page_no) == version_info_.end())
        version_info_[rid.page_no] = std::make_shared<PageVersionInfo>();
    auto page_version_info = version_info_[rid.page_no];

    version_lock.unlock();

    // 更新特定槽位的版本链接
    std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);

    // 如果提供了检查函数，则先检查
    if (check)
    {
        std::optional<UndoLink> current_link;
        auto it = page_version_info->prev_version_.find(rid.slot_no);
        if (it != page_version_info->prev_version_.end())
            current_link = it->second.prev_;

        if (!check(current_link))
            return false;
    }

    // 更新链接
    if (prev_link.has_value())
        page_version_info->prev_version_[rid.slot_no] = VersionUndoLink{*prev_link};
    else
        page_version_info->prev_version_.erase(rid.slot_no);

    return true;
}

/**
 * @brief 更新一个版本链接
 */
bool TransactionManager::UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> prev_version,
                                           std::function<bool(std::optional<VersionUndoLink>)> &&check)
{
    // 获取页面版本信息
    std::cout << "开始为第" << rid.page_no << "页第" << rid.slot_no << "槽位更新版本信息" << std::endl;
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
    if (version_info_.find(rid.page_no) == version_info_.end())
    {
        std::cout << "创建第" << rid.page_no << "页的版本信息" << std::endl;
        version_info_[rid.page_no] = std::make_shared<PageVersionInfo>();
    }
    auto page_version_info = version_info_[rid.page_no];

    version_lock.unlock();

    // 更新特定槽位的版本链接
    std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);

    // 如果提供了检查函数，则先检查
    if (check)
    {
        std::optional<VersionUndoLink> current_link;
        auto it = page_version_info->prev_version_.find(rid.slot_no);
        if (it != page_version_info->prev_version_.end())
            current_link = it->second;

        if (!check(current_link))
            return false;
    }

    // 更新链接
    if (prev_version.has_value())
    {
        std::cout << "上个版本存在值，更新版本链" << std::endl;
        std::cout << "为第" << rid.page_no << "页第" << rid.slot_no << "槽位更新版本信息" << std::endl;
        page_version_info->prev_version_[rid.slot_no] = *prev_version;
    }
    else
    {
        std::cout << "上个版本不存在值，删除版本链" << std::endl;
        page_version_info->prev_version_.erase(rid.slot_no);
    }

    return true;
}

/**
 * @brief 获取表堆元组的第一个撤销日志链接
 */
std::optional<UndoLink> TransactionManager::GetUndoLink(Rid rid)
{
    // 获取页面版本信息
    std::shared_lock<std::shared_mutex> version_lock(version_info_mutex_);
    auto version_info_it = version_info_.find(rid.page_no);
    if (version_info_it == version_info_.end())
        return std::nullopt;

    auto page_version_info = version_info_it->second;
    version_lock.unlock();

    // 获取特定槽位的版本链接
    std::shared_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    auto it = page_version_info->prev_version_.find(rid.slot_no);
    if (it == page_version_info->prev_version_.end())
        return std::nullopt;

    return it->second.prev_;
}

/**
 * @brief 获取表堆元组的第一个版本链接
 */
std::optional<VersionUndoLink> TransactionManager::GetVersionLink(Rid rid)
{
    // 获取页面版本信息
    std::cout << "开始寻找第" << rid.page_no << "页" << "第" << rid.slot_no << "槽位的版本信息" << std::endl;
    std::shared_lock<std::shared_mutex> version_lock(version_info_mutex_);
    auto version_info_it = version_info_.find(rid.page_no);
    if (version_info_it == version_info_.end())
    {
        std::cout << "未找到该页的版本信息" << std::endl;
        return std::nullopt;
    }

    auto page_version_info = version_info_it->second;
    version_lock.unlock();

    // 获取特定槽位的版本链接
    std::shared_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    auto it = page_version_info->prev_version_.find(rid.slot_no);
    if (it == page_version_info->prev_version_.end())
    {
        std::cout << "未找到该槽位的版本信息" << std::endl;
        return std::nullopt;
    }
    std::cout << "旧版本链接获取成功" << std::endl;
    return it->second;
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志。如果事务不存在，返回 nullopt。
 */
std::optional<UndoLog> TransactionManager::GetUndoLogOptional(UndoLink link)
{
    if (link.prev_txn_ == INVALID_TXN_ID)
        return std::nullopt;

    // 获取事务
    std::unique_lock<std::mutex> lock(latch_);
    auto txn_it = txn_map.find(link.prev_txn_);
    if (txn_it == txn_map.end())
        return std::nullopt;
    lock.unlock();

    // 获取撤销日志
    auto txn = txn_it->second;
    if (link.prev_log_idx_ >= static_cast<int>(txn->GetUndoLogNum()))
        throw LogIndexOutOfBoundError();

    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志
 */
UndoLog TransactionManager::GetUndoLog(UndoLink link)
{
    if (link.prev_txn_ == INVALID_TXN_ID)
        throw UndoLinkNotFoundError();

    // 获取事务
    std::unique_lock<std::mutex> lock(latch_);
    auto txn_it = txn_map.find(link.prev_txn_);
    if (txn_it == txn_map.end())
        throw UndoLinkNotFoundError();
    lock.unlock();

    // 获取撤销日志
    auto txn = txn_it->second;
    if (link.prev_log_idx_ >= static_cast<int>(txn->GetUndoLogNum()))
        throw LogIndexOutOfBoundError();

    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 垃圾回收。仅在所有事务都未访问时调用
 */
void TransactionManager::GarbageCollection(LogManager *log_manager)
{
    std::cout << "开始垃圾回收" << std::endl;
    // 获取当前最低读时间戳（水印）
    timestamp_t watermark = GetWatermark();
    std::cout << "当前水印为" << watermark << std::endl;

    // 遍历所有页面的版本信息
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);

    // std::cout<<"check"<<std::endl;
    for (auto page_it = version_info_.begin(); page_it != version_info_.end();)
    {
        std::cout << "开始遍历版本信息" << std::endl;
        auto page_version_info = page_it->second;

        // 锁定当前页面的版本信息
        std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
        // std::cout<<"check"<<std::endl;
        // 遍历该页面的所有槽位版本信息
        for (auto slot_it = page_version_info->prev_version_.begin();
             slot_it != page_version_info->prev_version_.end();)
        {
            // std::cout<<"开始遍历槽位版本信息"<<std::endl;
            auto version_link = slot_it->second;
            auto current_link = version_link.prev_;
            // 检查该版本链路是否可以被清理
            bool can_remove = false;

            // 如果链接无效，可以直接移除
            if (!current_link.IsValid())
            {
                slot_it = page_version_info->prev_version_.erase(slot_it);
                continue;
            }
            else
            {
                // std::cout<<"开始检查版本链接"<<std::endl;
                // 检查链接指向的事务是否仍然存在
                // std::unique_lock<std::mutex> txn_lock(latch_);
                // std::cout<<"开始锁定事务"<<std::endl;
                std::cout << "当前访问的是第" << page_it->first << "页" << slot_it->first << "号槽位的版本信息" << std::endl;
                std::cout << "当前版本所属事务ID为" << current_link.prev_txn_ << std::endl;
                std::cout << "当前版本处于事务的第" << current_link.prev_log_idx_ << "个undo log" << std::endl;
                auto undo_log_optional = GetUndoLogOptional(current_link);
                // std::cout<<"check"<<std::endl;
                // std::cout<<"开始检查事务"<<std::endl;
                if (!undo_log_optional.has_value())
                {
                    std::cout << "错误！当前版本信息已丢失" << std::endl;
                    can_remove = true;
                }
                else
                {
                    auto undo_log = *undo_log_optional;
                    if (!undo_log.prev_version_.IsValid())
                    {
                        std::cout << "该槽位不存在先前版本" << std::endl;
                        slot_it++;
                        continue;
                    }
                    if (undo_log.is_deleted_)
                    {
                        std::cout << "当前槽位版本已被删除，准备删除元组物理信息" << std::endl;
                        Rid rid;
                        rid.page_no = page_it->first;
                        rid.slot_no = slot_it->first;
                        auto txn = txn_map.find(current_link.prev_txn_)->second;
                        auto context = std::make_shared<Context>(lock_manager_, log_manager, txn);
                        sm_manager_->fhs_.at(undo_log.tab_name_).get()->delete_record(rid, context.get());
                        slot_it = page_version_info->prev_version_.erase(slot_it);
                        continue;
                    }
                    auto next_link = undo_log.prev_version_;
                    std::cout << "上一个版本链路为" << next_link.prev_txn_ << "事务的第" << next_link.prev_log_idx_ << "个undo log" << std::endl;
                    auto next_undo_log_optional = GetUndoLogOptional(next_link);
                    if (!next_undo_log_optional.has_value())
                    {
                        std::cout << "错误！上一个版本信息已丢失" << std::endl;
                        undo_log.prev_version_ = UndoLink();
                        auto txn_it = txn_map.find(current_link.prev_txn_);
                        auto txn = txn_it->second;
                        txn->ModifyUndoLog(current_link.prev_log_idx_, undo_log);
                        slot_it++;
                        continue;
                    }
                    auto next_undo_log = *next_undo_log_optional;
                    if (next_undo_log.ts_ <= watermark)
                    {
                        std::cout << "上一个在" << next_undo_log.ts_ << "时刻提交的版本链路已被清除" << std::endl;
                        undo_log.prev_version_ = UndoLink();
                        auto txn_it = txn_map.find(current_link.prev_txn_);
                        auto txn = txn_it->second;
                        txn->ModifyUndoLog(current_link.prev_log_idx_, undo_log);
                    }
                }
                // txn_lock.unlock();
            }

            // 根据判断结果决定是否移除该版本链接
            if (can_remove)
                slot_it = page_version_info->prev_version_.erase(slot_it);
            else
                slot_it++;
        }
        // std::cout<<"槽位信息遍历结束"<<std::endl;
        //  如果页面没有任何版本信息了，可以移除该页面条目
        if (page_version_info->prev_version_.empty())
            page_it = version_info_.erase(page_it);
        else
            page_it++;
    }

    // 释放所有已提交事务的undo logs内存
    // std::unique_lock<std::mutex> txn_map_lock(latch_);
    // for (auto &txn_pair : txn_map)
    // {
    //     std::cout<<"开始释放undo_logs内存"<<std::endl;
    //     auto *txn = txn_pair.second;
    //     // 只有当事务已提交且其提交时间早于水印时，才能释放其undo logs内存
    //     if (txn->get_state() == TransactionState::COMMITTED && txn->get_commit_ts() <= watermark)
    //     {
    //         // 释放undo logs内存
    //         {
    //             // std::scoped_lock<std::mutex> txn_lock(txn->latch_);
    //             std::vector<UndoLog> empty_vector;
    //             txn->get_undo_log().swap(empty_vector);
    //         }
    //         std::cout << "释放事务 " << txn->get_transaction_id() << " 的undo logs内存" << std::endl;
    //     }
    // }
    // txn_map_lock.unlock();
}

void TransactionManager::checkpoint(Context *context, SmManager *sm_manager)
{
    // std::scoped_lock lock(latch_);
    // this->commit(context->txn_, context->log_mgr_);
    // // 等待现有事务完成
    // std::mutex mtx;
    // std::unique_lock<std::mutex> lck(mtx);
    // cv_.wait(lck, [&]()
    //          { return std::all_of(txn_map.begin(), txn_map.end(), [&](const auto &pair)
    //                               { return pair.second->get_state() == TransactionState::COMMITTED || pair.second->get_state() == TransactionState::ABORTED; }); });
    // // 刷新磁盘
    // sm_manager->flush_all_pages();
    // std::cout << "finish flush all pages" << std::endl;
    // // 添加日志
    // CheckpointLogRecord log_record;
    // context->log_mgr_->add_checkpoint_log(&log_record);
}