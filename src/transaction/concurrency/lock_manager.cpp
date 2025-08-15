/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */
#include "lock_manager.h"

bool LockManager::lock_on_record(Transaction* txn, const Rid& rid, int tab_fd,LockMode lock_mode) 
{
    LockDataId lock_data_id(tab_fd, rid, LockDataType::RECORD);
    std::unique_lock<std::mutex> lock(latch_);

    // 检查事务状态
    if (txn->get_state() == TransactionState::ABORTED || txn->get_state() == TransactionState::COMMITTED) 
        return false;

    // 获取或创建锁队列
    auto& lock_queue = lock_table_[lock_data_id];

    // 检查是否已经持有该锁
    for (auto& request : lock_queue.request_queue_) 
        if (request.txn_id_ == txn->get_transaction_id() && request.lock_mode_ == lock_mode && request.granted_) 
            return true;

    // 添加锁请求
    LockRequest request(txn->get_transaction_id());
    switch(lock_mode)
    {
        case LockMode::SHARED:
            request.lock_mode_ = LockMode::SHARED;
            std::cout<<"准备为fd:"<<tab_fd<<"第"<<rid.page_no<<"页第"<<rid.slot_no<<"个槽位加上共享锁"<<std::endl;
            break;
        case LockMode::EXCLUSIVE:
            request.lock_mode_ = LockMode::EXCLUSIVE;
            std::cout<<"准备为fd:"<<tab_fd<<"第"<<rid.page_no<<"页第"<<rid.slot_no<<"个槽位加上排他锁"<<std::endl;
            break;
    }
    lock_queue.request_queue_.push_back(request);  

    // 检查是否可以立即授予锁
    bool can_grant = !IsGroupConflict(lock_mode, lock_queue.group_lock_mode_);

    if (can_grant) 
    {
        // 授予锁
        lock_queue.request_queue_.back().granted_ = true;
        lock_queue.group_lock_mode_ = GetGroupLockMode(lock_queue);
        
        // 添加到事务的锁集合中
        txn->get_lock_set()->insert(lock_data_id);
        return true;
    } 
    else 
    {
        std::cout<<"与组锁模式发生矛盾，此时不能立刻授予锁"<<std::endl;
        // 检查是否会导致死锁
        if (HasDeadlock(txn->get_transaction_id(), lock_data_id)) 
        {
            // 如果会导致死锁，拒绝锁请求并中止事务
            lock_queue.request_queue_.pop_back();
            throw TransactionAbortException(txn->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
        }

        std::cout<<"准备等待锁被授予"<<std::endl;
        // 等待锁被授予
        while (!lock_queue.request_queue_.back().granted_) 
        {
            lock_queue.cv_.wait(lock);
            
            // 检查事务是否被中止
            if (txn->get_state() == TransactionState::ABORTED) 
            {
                // 从队列中移除请求
                lock_queue.request_queue_.pop_back();
                return false;
            }
        }

        std::cout<<"唤醒！锁被授予"<<std::endl;
        // 添加到事务的锁集合中
        txn->get_lock_set()->insert(lock_data_id);
        return true;
    }    

}

bool LockManager::lock_on_table(Transaction* txn,int tab_fd,LockMode lock_mode)
{
    LockDataId lock_data_id(tab_fd, LockDataType::TABLE);
    std::unique_lock<std::mutex> lock(latch_);

    // 检查事务状态
    if (txn->get_state() == TransactionState::ABORTED || txn->get_state() == TransactionState::COMMITTED) 
        return false;

    // 获取或创建锁队列
    auto& lock_queue = lock_table_[lock_data_id];

    // 检查是否已经持有该锁
    for (auto& request : lock_queue.request_queue_) 
        if (request.txn_id_ == txn->get_transaction_id() && request.lock_mode_ == lock_mode && request.granted_) 
            return true;

    // 添加锁请求
    LockRequest request(txn->get_transaction_id());
    switch(lock_mode)
    {
        case LockMode::SHARED:
            request.lock_mode_ = LockMode::SHARED;
            std::cout<<"准备为fd:"<<tab_fd<<"加上共享锁"<<std::endl;
            break;
        case LockMode::EXCLUSIVE:
            request.lock_mode_ = LockMode::EXCLUSIVE;
            std::cout<<"准备为fd:"<<tab_fd<<"加上排他锁"<<std::endl;
            break;
        case LockMode::INTENTION_SHARED:
            request.lock_mode_ = LockMode::INTENTION_SHARED;
            std::cout<<"准备为fd:"<<tab_fd<<"加上意向共享锁"<<std::endl;
            break;
    }
    lock_queue.request_queue_.push_back(request);  

    // 检查是否可以立即授予锁
    bool can_grant = !IsGroupConflict(lock_mode, lock_queue.group_lock_mode_);

    if (can_grant) 
    {
        // 授予锁
        lock_queue.request_queue_.back().granted_ = true;
        lock_queue.group_lock_mode_ = GetGroupLockMode(lock_queue);
        
        // 添加到事务的锁集合中
        txn->get_lock_set()->insert(lock_data_id);
        return true;
    } 
    else 
    {
        std::cout<<"与组锁模式发生矛盾，此时不能立刻授予锁"<<std::endl;
        // 检查是否会导致死锁
        if (HasDeadlock(txn->get_transaction_id(), lock_data_id)) 
        {
            // 如果会导致死锁，拒绝锁请求并中止事务
            lock_queue.request_queue_.pop_back();
            throw TransactionAbortException(txn->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
        }
        
        std::cout<<"准备等待锁被授予"<<std::endl;
        // 等待锁被授予
        while (!lock_queue.request_queue_.back().granted_) 
        {
            std::cout<<"事务被加入等待队列"<<std::endl;
            lock_queue.cv_.wait(lock);
            
            std::cout<<"事务被唤醒"<<std::endl;
            // 检查事务是否被中止
            if (txn->get_state() == TransactionState::ABORTED) 
            {
                // 从队列中移除请求
                lock_queue.request_queue_.pop_back();
                return false;
            }
        }
        
        std::cout<<"唤醒！锁被授予"<<std::endl;
        // 添加到事务的锁集合中
        txn->get_lock_set()->insert(lock_data_id);
        return true;
    }        

}

/**
 * @description: 申请行级共享锁
 * @return {bool} 加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {Rid&} rid 加锁的目标记录ID 记录所在的表的fd
 * @param {int} tab_fd
 */
bool LockManager::lock_shared_on_record(Transaction* txn, const Rid& rid, int tab_fd) 
{
   return lock_on_record(txn, rid, tab_fd,LockMode::SHARED);      
}

/**
 * @description: 申请行级排他锁
 * @return {bool} 加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {Rid&} rid 加锁的目标记录ID
 * @param {int} tab_fd 记录所在的表的fd
 */
bool LockManager::lock_exclusive_on_record(Transaction* txn, const Rid& rid, int tab_fd) 
{
    return lock_on_record(txn, rid, tab_fd, LockMode::EXCLUSIVE);
}

/**
 * @description: 申请表级读锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_shared_on_table(Transaction* txn, int tab_fd) 
{
    return lock_on_table(txn, tab_fd, LockMode::SHARED);
}

/**
 * @description: 申请表级写锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_exclusive_on_table(Transaction* txn, int tab_fd) 
{    
    return lock_on_table(txn, tab_fd, LockMode::EXCLUSIVE);
}

/**
 * @description: 申请表级意向读锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_IS_on_table(Transaction* txn, int tab_fd) 
{    
    return lock_on_table(txn, tab_fd, LockMode::INTENTION_SHARED);
}

/**
 * @description: 申请表级意向写锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_IX_on_table(Transaction* txn, int tab_fd) 
{    
    return lock_on_table(txn, tab_fd, LockMode::INTENTION_EXCLUSIVE);
}

/**
 * @description: 释放锁
 * @return {bool} 返回解锁是否成功
 * @param {Transaction*} txn 要释放锁的事务对象指针
 * @param {LockDataId} lock_data_id 要释放的锁ID
 */
bool LockManager::unlock(Transaction* txn, LockDataId lock_data_id) 
{
    std::unique_lock<std::mutex> lock(latch_);
    if(lock_data_id.type_ == LockDataType::TABLE) std::cout<<"准备解锁 类型为表级锁 fd为"<<lock_data_id.fd_<<std::endl;
    if(lock_data_id.type_ == LockDataType::RECORD) std::cout<<"准备解锁 类型为行级锁 fd为"<<lock_data_id.fd_<<" rid为"<<lock_data_id.rid_.page_no<<lock_data_id.rid_.slot_no<<std::endl;
    // 检查锁表中是否存在该锁
    auto it_ = lock_table_.find(lock_data_id);
    if (it_ == lock_table_.end())
    {
        std::cout<<"错误！ 锁表中不存在该锁"<<std::endl;
        return false;
    }
    
    auto& lock_queue = it_->second;
    
    // 查找该事务持有的锁
    auto it = std::find_if(lock_queue.request_queue_.begin(), lock_queue.request_queue_.end(),
        [txn](const LockRequest& request) {
            return request.txn_id_ == txn->get_transaction_id() && request.granted_;
        });
    
    if (it == lock_queue.request_queue_.end()) 
    {
        std::cout<<"错误! 该元组上未找到可以释放的属于该事务的锁"<<std::endl;
        return false;
    }
    
    // 移除锁请求
    lock_queue.request_queue_.erase(it);
    
    // 更新组锁模式
    lock_queue.group_lock_mode_ = GetGroupLockMode(lock_queue);
    switch(lock_queue.group_lock_mode_)
    {
        case GroupLockMode::NON_LOCK:
            std::cout<<"组锁模式为非锁"<<std::endl;
            break;
        case GroupLockMode::S:
            std::cout<<"组锁模式为共享锁"<<std::endl;
            break;
        case GroupLockMode::X:
            std::cout<<"组锁模式为排他锁"<<std::endl;
            break;
        case GroupLockMode::IS:
            std::cout<<"组锁模式为意向共享锁"<<std::endl;
            break;
        case GroupLockMode::IX:
            std::cout<<"组锁模式为意向排他锁"<<std::endl;
            break;
    }
    
    // 从事务的锁集合中移除
    txn->get_lock_set()->erase(lock_data_id);
    
    std::cout<<"成功释放锁 准备唤起其他等待锁的事务"<<std::endl;

    // 随机为一个等待的事务加锁
    GrantWaitingLocks(lock_queue);
    
    // 唤醒等待队列中的其他事务
    lock_queue.cv_.notify_all();
    
    return true;
}

LockManager::GroupLockMode LockManager::GetGroupLockMode(LockRequestQueue& lock_queue) 
{
    GroupLockMode mode = GroupLockMode::NON_LOCK;
    
    for (auto& request : lock_queue.request_queue_) 
    {
        if (!request.granted_) continue;
        
        switch (request.lock_mode_) 
        {
            case LockMode::SHARED:
                if (mode < GroupLockMode::S) mode = GroupLockMode::S;
                break;
            case LockMode::EXCLUSIVE:
                return GroupLockMode::X;
            case LockMode::INTENTION_SHARED:
                if (mode < GroupLockMode::IS) mode = GroupLockMode::IS;
                break;
            case LockMode::INTENTION_EXCLUSIVE:
                if (mode < GroupLockMode::IX) mode = GroupLockMode::IX;
                break;
            case LockMode::S_IX:
                if(mode < GroupLockMode::SIX) mode = GroupLockMode::SIX;
                break;
        }
    }
    
    return mode;
}


/**
 * @description: 检查是否与其他锁冲突
 * @return {bool} 是否冲突
 * @param {LockMode} mode1 锁模式1
 * @param {LockMode} mode2 锁模式2
 */
bool LockManager::IsConflict(LockMode mode1, LockMode mode2) 
{
    // 冲突矩阵
    //       S   X  IS  IX SIX
    //  S    0   1   0   1   1
    //  X    1   1   1   1   1
    // IS    0   1   0   0   0
    // IX    1   1   0   0   1
    // SIX   1   1   0   1   1
    
    if (mode1 == LockMode::EXCLUSIVE || mode2 == LockMode::EXCLUSIVE)
        return true;
        
    if (mode1 == LockMode::SHARED && (mode2 == LockMode::INTENTION_EXCLUSIVE || mode2 == LockMode::S_IX))
        return true;
        
    if (mode1 == LockMode::INTENTION_EXCLUSIVE && (mode2 == LockMode::SHARED || mode2 == LockMode::S_IX))
        return true;
        
    if (mode1 == LockMode::S_IX && (mode2 == LockMode::SHARED || mode2 == LockMode::INTENTION_EXCLUSIVE || mode2 == LockMode::S_IX))
        return true;
           
    return false;
}

/**
 * @description: 检查请求锁模式与组锁模式是否冲突
 * @return {bool} 是否冲突
 * @param {LockMode} request_lock_mode 请求的锁模式
 * @param {GroupLockMode} group_lock_mode 组锁模式
 */
bool LockManager::IsGroupConflict(LockMode request_lock_mode, GroupLockMode group_lock_mode) 
{
    // 根据组锁模式快速判断是否冲突，避免遍历整个队列
    switch (group_lock_mode) 
    {
        case GroupLockMode::NON_LOCK:
            // 没有已授予的锁，不冲突
            return false;
            
        case GroupLockMode::IS:
            // 只有意向共享锁，与共享锁和意向共享锁不冲突
            return (request_lock_mode == LockMode::EXCLUSIVE);
            
        case GroupLockMode::IX:
            // 只有意向排他锁，与共享锁、意向排他锁和SIX锁冲突
            return (request_lock_mode == LockMode::SHARED || 
                    request_lock_mode == LockMode::EXCLUSIVE || 
                    request_lock_mode == LockMode::S_IX);
            
        case GroupLockMode::S:
            // 只有共享锁，与排他锁、意向排他锁和SIX锁冲突
            return (request_lock_mode == LockMode::EXCLUSIVE || 
                    request_lock_mode == LockMode::INTENTION_EXCLUSIVE || 
                    request_lock_mode == LockMode::S_IX);
            
        case GroupLockMode::SIX:
            // 有SIX锁，与所有锁都冲突
            return request_lock_mode != LockMode::INTENTION_SHARED;
            
        case GroupLockMode::X:
            // 有排他锁，与所有锁都冲突
            return true;
    }
    
    return true;
}


/**
 * @description: 检查是否存在死锁
 * @return {bool} 是否存在死锁
 * @param {Transaction*} txn 请求锁的事务
 * @param {LockDataId} lock_data_id 锁的数据项ID
 */
bool LockManager::HasDeadlock(txn_id_t txn_id, LockDataId lock_data_id) 
{
    std::unordered_set<txn_id_t> visited;
    std::queue<txn_id_t> queue;
    
    // 将当前事务加入队列
    queue.push(txn_id);
    visited.insert(txn_id);
    
    // BFS检测是否存在等待环
    while (!queue.empty()) 
    {
        txn_id_t current_txn_id = queue.front();
        queue.pop();
        
        // 查找当前事务正在等待的锁
        for (auto& pair : lock_table_) 
        {
            auto& lock_queue = pair.second.request_queue_;
            for (auto& request : lock_queue) 
            {
                // 如果当前事务正在等待其他事务持有的锁
                if (request.txn_id_ == current_txn_id && !request.granted_) 
                {
                    // 查找持有该锁的事务
                    for (auto& holder_request : lock_queue) 
                    {
                        if (holder_request.granted_ && visited.find(holder_request.txn_id_) == visited.end()) 
                        {
                            // 如果找到环
                            if (holder_request.txn_id_ == txn_id) 
                                return true;
                            visited.insert(holder_request.txn_id_);
                            queue.push(holder_request.txn_id_);
                        }
                    }
                }
            }
        }
    }
    
    return false;
}


/**
 * @description: 检查并授予等待中的锁请求
 * @param {LockRequestQueue&} lock_queue 锁队列
 */
void LockManager::GrantWaitingLocks(LockRequestQueue& lock_queue) 
{
    std::cout<< "检查等待队列,准备为等待事务上锁" << std::endl;
    // 遍历等待队列，检查是否有请求可以被授予
    std::cout<< "等待队列长度为" << lock_queue.request_queue_.size() << std::endl;
    for (auto& request : lock_queue.request_queue_) 
    {
        if (request.granted_) continue; // 已经授予的跳过
        
        std::cout<<"检查事务" << request.txn_id_ << "的锁请求" << std::endl;
        // 检查是否可以授予这个锁
        LockMode request_mode = request.lock_mode_;
        bool can_grant = !IsGroupConflict(request_mode, lock_queue.group_lock_mode_);
        
        if (can_grant) 
        {
            request.granted_ = true;
            std::cout << "为事务" << request.txn_id_ <<"上锁"<< std::endl;
        }
        // 更新组锁模式
        lock_queue.group_lock_mode_ = GetGroupLockMode(lock_queue);
    }
}