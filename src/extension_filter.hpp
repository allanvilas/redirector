#ifndef EXTENSION_FILTER_HPP
#define EXTENSION_FILTER_HPP

#include <boost/algorithm/string.hpp>
#include <boost/noncopyable.hpp>
#include <set>
#include <stdexcept>
#include <string>

class extension_filter : boost::noncopyable
{
    public:
        extension_filter();

        bool load(const std::string &url);

        bool is_binary() const;
        bool is_audio() const;
        bool is_video() const;

    private:
        std::string ext_;
        std::set<std::string> binary_exts_, audio_exts_, video_exts_;

        bool do_load(const std::string &url);
};

inline extension_filter::extension_filter()
{
    binary_exts_.insert("exe");
    binary_exts_.insert("zip");
    binary_exts_.insert("rar");
    binary_exts_.insert("7zip");
    binary_exts_.insert("ace");
    binary_exts_.insert("tar");
    binary_exts_.insert("gz");
    binary_exts_.insert("bz2");
    binary_exts_.insert("tgz");
    binary_exts_.insert("tbz2");
    binary_exts_.insert("pif");
    binary_exts_.insert("bat");
    binary_exts_.insert("com");
    binary_exts_.insert("scr");

    audio_exts_.insert("mp3");
    audio_exts_.insert("ra");
    audio_exts_.insert("ram");
    audio_exts_.insert("wma");
    audio_exts_.insert("flac");
    audio_exts_.insert("ogg");
    audio_exts_.insert("mpc");
    audio_exts_.insert("mac");
    audio_exts_.insert("midi");
    audio_exts_.insert("wav");

    video_exts_.insert("avi");
    video_exts_.insert("mpg");
    video_exts_.insert("mpeg");
    video_exts_.insert("mov");
    video_exts_.insert("rm");
}

inline bool extension_filter::is_binary() const
{
    return binary_exts_.find(ext_) != binary_exts_.end();
}

inline bool extension_filter::is_audio() const
{
    return audio_exts_.find(ext_) != audio_exts_.end();
}

inline bool extension_filter::is_video() const
{
    return video_exts_.find(ext_) != video_exts_.end();
}

inline bool extension_filter::load(const std::string &url)
{
    try { return do_load(url); }
    catch (std::out_of_range &) { return false; }
}

inline bool extension_filter::do_load(const std::string &url)
{
    std::string::size_type last_slash = url.rfind('/');
    if (last_slash == std::string::npos)
        return false;

    std::string::size_type dot = url.find('.', last_slash + 2);
    if (dot == std::string::npos)
        return false;

    std::string::size_type question_mark = url.find('?', last_slash + 1);

    if (question_mark == std::string::npos) {
        ext_ = url.substr(dot + 1);
    }
    else {
        if (dot > question_mark)
            return false;
        ext_ = url.substr(dot + 1, question_mark - dot - 1);
    }

    boost::to_lower(ext_);
    return true;
}

#endif
