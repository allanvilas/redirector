

#include "user_limit.hpp"

#define USER_MAP_NAME "user_limit::user_map"
#define USER_LIST_NAME "user_limit::user_list"


user_limit g_user_limit;

void user_limit::load() {
    num_users_ = g_config_manager.get_user_limit_count();
    user_timeout_secs_ = g_config_manager.get_user_limit_timeout();

    scoped_lock<interprocess_mutex> lock(g_shared_memory_manager.get_lock());
    managed_shared_memory &seg = g_shared_memory_manager.segment();

    user_list_ = seg.find_or_construct<CacheList>(USER_LIST_NAME)(seg.get_segment_manager());
    user_map_ = seg.find_or_construct<CacheMap>(USER_MAP_NAME)(seg.get_segment_manager());

}

bool user_limit::insert(std::string& ip_) {
	std::time_t curr_time = std::time(NULL);
    scoped_lock<interprocess_mutex> lock(g_shared_memory_manager.get_lock());
    iproc::string ip(g_shared_memory_manager.segment().get_segment_manager());
    ip = ip_.c_str();

	if (num_users_ == 0) {
        // No user limit. No need to check nor log.
		return true;
	}

    // Clear data if container is bigger than the necessary.
    // The limit might have changed between runs.
    if(user_map_->size() > num_users_){
        LOGGER_LOG_WARN("<warn> User limit changed: clearing old data.");
        user_map_->clear();
        user_list_->clear();
    }

    // Erase entry if it already exists to be updated later (moved up front).
    CacheMap::iterator iter = user_map_->find(ip);

    if (iter != user_map_->end()){
        user_list_->erase(iter->second);
        user_map_->erase(ip);
	}

    if (user_map_->size() == num_users_) {
        // If map is full, check if last entry is old enough to be deleted.
        if (user_list_->back().second > curr_time - user_timeout_secs_) {
			return false;
		}

        user_map_->erase(user_list_->back().first);
        user_list_->pop_back();
	}

    user_list_->push_front(std::make_pair(ip, curr_time));
    (*user_map_)[ip] = user_list_->begin();

	return true;
}
