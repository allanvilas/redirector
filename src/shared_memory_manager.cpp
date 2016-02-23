#include <cstdio>
#include "shared_memory_manager.hpp"
#include "logger.hpp"


#define SHM_SEGMENT_NAME "RedirectorSHM$$12ef34cd56ab78$$"
#define SHM_CONTROL_SEGMENT_NAME "ControlSHM$$5555aaaa5a5a5a$$"
#define SHM_CONTROL_SEGMENT_ALLOCATION 4096

#define SHM_PREFIX "$_SYSTEM__shm_"
#define SHM_NAME_LOCK       SHM_PREFIX "lock"
#define SHM_NAME_TIMESTAMP  SHM_PREFIX "timestamp"
#define SHM_NAME_CLEANUP    SHM_PREFIX "cleanup"
#define SHM_NAME_MGR_INFO   SHM_PREFIX "mgr_info"

shared_memory_manager g_shared_memory_manager;

shared_memory_manager::shared_memory_manager() {
    //remove_all_segments();

    // Unless this segment is manually removed, this memory might be kept
    // alive by the OS for an indetermined period.
    // Therefore, any changes on allocation size may not take effect!
    control_segment_ = new managed_shared_memory(open_or_create,
                                                 SHM_CONTROL_SEGMENT_NAME,
                                                 SHM_CONTROL_SEGMENT_ALLOCATION);

    control_memory_lock_= control_segment_->find_or_construct
            <interprocess_mutex>(SHM_NAME_LOCK)();
    scoped_lock<interprocess_mutex> ctrl_lock(*control_memory_lock_);

    timestamp_version_ = COMPILE_TIMESTAMP;
    iproc::string *timestamp = control_segment_->find_or_construct<iproc::string>
            (SHM_NAME_TIMESTAMP)("", control_segment_->get_segment_manager());

    bool& cleanup_required = *control_segment_->find_or_construct<bool>(SHM_NAME_CLEANUP)(false);

    if (timestamp->empty() or *timestamp != timestamp_version_.c_str()) {
        // Replace old timestamp if any
        *timestamp = timestamp_version_.c_str();
        cleanup_required = true;
    }

    create_segment(cleanup_required);

    if (cleanup_required){
        cleanup_required = false;
        LOGGER_LOG_INFO("<info> Shared memory cleanup executed.");
    } else if (!segment().check_sanity()) {
        create_segment(true);
        LOGGER_LOG_WARN("<warn> Shared memory cleanup executed: Corrupted!");
    }

    memory_lock_ = segment().find_or_construct<interprocess_mutex>(SHM_NAME_LOCK)();

    scoped_lock<interprocess_mutex> mem_lock(get_lock());

    proc_manager_ = segment().find_or_construct<manager_info>(SHM_NAME_MGR_INFO)();
    proc_manager_->process_counter++;
    LOGGER_LOG_INFO("<info> Active Redirector Processes: %d", proc_manager_->process_counter);

}


shared_memory_manager::~shared_memory_manager() {
    bool activate_cleanup = false;

    if(segment_ && memory_lock_ && proc_manager_){
        scoped_lock<interprocess_mutex> lock(*memory_lock_);

        if (--proc_manager_->process_counter <= 0) {
            activate_cleanup = true;
        }
    } else {
        activate_cleanup = true;
    }
    //LOGGER_LOG_INFO("<info> Cleaning up. Process counter: %d", proc_manager_->process_counter);
    delete segment_;

    if (activate_cleanup && control_segment_ && control_memory_lock_) {
        scoped_lock<interprocess_mutex> lock(*control_memory_lock_);
        bool& cleanup_required = *control_segment_->find_or_construct<bool>(SHM_NAME_CLEANUP)(true);
        cleanup_required = true;
    }
    delete control_segment_;
    //LOGGER_LOG_DEBUG("<debug> Shared memory cleanup complete");
}


void shared_memory_manager::remove_all_segments() {
    remove_segment(SHM_CONTROL_SEGMENT_NAME);
    remove_segment();
}


void shared_memory_manager::remove_segment(const char *name) {
    if (name == NULL) {
        name = SHM_SEGMENT_NAME;
    }
    shared_memory_object::remove(name);
}


void shared_memory_manager::create_segment(bool remove_first) {
    if (remove_first) {
        remove_segment();
    }
    segment_ = new managed_shared_memory(open_or_create,
                                         SHM_SEGMENT_NAME,
                                         SHM_SEGMENT_ALLOCATION);
}
