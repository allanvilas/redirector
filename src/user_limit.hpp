#ifndef USER_LIMIT_HPP
#define USER_LIMIT_HPP

#include <ctime>
#include <string>
#include <list>

#include <boost/noncopyable.hpp>
#include <boost/unordered_map.hpp>
#include <boost/functional/hash.hpp>
#include <boost/interprocess/containers/list.hpp>
#include <boost/interprocess/containers/map.hpp>

#include "config_manager.hpp"
#include "shared_memory_manager.hpp"
#include "logger.hpp"

class user_limit : private boost::noncopyable {

	public:
		size_t size() const {
            return user_map_->size();
		}
        void load();
		bool insert(std::string& ip);

	private:
        size_t num_users_;
		std::time_t user_timeout_secs_;

        // Typedef for containers with shared memory allocators
        typedef iproc::string KeyType;
        typedef std::time_t ValueType;

        typedef std::pair<KeyType, ValueType> EntryPair;
        typedef boost::interprocess::allocator<EntryPair, iproc::segment_manager_t> EntryPairAllocator;

        typedef boost::interprocess::list<EntryPair, EntryPairAllocator> CacheList;

        typedef std::pair<KeyType, CacheList::iterator> CachePair;
        typedef boost::interprocess::allocator<CachePair, iproc::segment_manager_t> CachePairAllocator;

        typedef boost::unordered_map
            < KeyType, CacheList::iterator
            , boost::hash<KeyType>, std::equal_to<KeyType>
            , CachePairAllocator> CacheMap;

        CacheList *user_list_;
        CacheMap *user_map_;

};

extern user_limit g_user_limit;

#endif
