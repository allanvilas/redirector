#ifndef USER_LIMIT_HPP
#define USER_LIMIT_HPP

#include <ctime>
#include <string>
#include <list>
#include <boost/noncopyable.hpp>
#include <boost/unordered_map.hpp>

#include "config_manager.hpp"

class user_limit : private boost::noncopyable {

	public:
		size_t size() const {
			return user_map_.size();
		}

		bool insert(std::string& ip);

		void load() {
			num_users_ = g_config_manager.get_user_limit_count();
			user_timeout_secs_ = g_config_manager.get_user_limit_timeout();
		}

	private:
		size_t num_users_;
		std::time_t user_timeout_secs_;

		// Typedef for Entry pair
		typedef std::pair<std::string, std::time_t> EntryPair;
		typedef std::list<EntryPair> CacheList;
		typedef boost::unordered_map<std::string, CacheList::iterator> CacheMap;

	public:
		CacheList user_list_;
		CacheMap user_map_;

};

extern user_limit g_user_limit;

#endif