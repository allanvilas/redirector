

#include "user_limit.hpp"

user_limit g_user_limit;

bool user_limit::insert(std::string& ip) {
	std::time_t curr_time = std::time(NULL);

	if (num_users_ == 0) {
		// No user limit. No need to check nor log
		return true;
	}

	// Sanity check:
	// assert(user_map_.size() <= num_users_);

	// Erase entry if it already exists to be updated later (moved up front)
	CacheMap::iterator iter = user_map_.find(ip);

	if (iter != user_map_.end()){
		user_list_.erase(iter->second);
		user_map_.erase(ip);
	}

	if (user_map_.size() == num_users_) {
		// If map is full, check if last entry is old enough to be deleted
		if (user_list_.back().second > curr_time - user_timeout_secs_) {
			return false;
		}

		user_map_.erase(user_list_.back().first);
		user_list_.pop_back();
	}

	user_list_.push_front(std::make_pair(ip, curr_time));
	user_map_[ip] = user_list_.begin();

	return true;
}