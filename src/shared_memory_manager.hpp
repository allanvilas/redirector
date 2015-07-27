#ifndef SHARED_MEMORY_MANAGER_HPP
#define SHARED_MEMORY_MANAGER_HPP

#include <boost/noncopyable.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/containers/string.hpp>
#include <boost/interprocess/containers/list.hpp>

#include "timestamp.hpp"

#define SHM_SEGMENT_ALLOCATION 1024*1024


using namespace boost::interprocess;

namespace iproc {

    typedef managed_shared_memory::segment_manager segment_manager_t;
    typedef allocator<void, segment_manager_t> void_allocator;
    typedef allocator<char, segment_manager_t> char_allocator;
    typedef basic_string<char, std::char_traits<char>, char_allocator> string;
    typedef allocator<string, segment_manager_t> string_allocator;

}


class manager_info : private boost::noncopyable {
    public:
        manager_info():
            process_counter(0){}

        int process_counter;
};



class shared_memory_manager : private boost::noncopyable {

	public:
        shared_memory_manager();
        ~shared_memory_manager();
        inline managed_shared_memory& segment() const {
            return *segment_;
        }

        inline interprocess_mutex& get_lock() const{
            return *memory_lock_;
        }

    private:
        void create_segment(bool = false);
        void remove_segment(const char * = NULL);
        void remove_all_segments();

        // Control
        managed_shared_memory *control_segment_;
        interprocess_mutex *control_memory_lock_;
        std::string timestamp_version_;

        // Data
        managed_shared_memory *segment_;
        interprocess_mutex *memory_lock_;
        manager_info *proc_manager_;
};


extern shared_memory_manager g_shared_memory_manager;

#endif
