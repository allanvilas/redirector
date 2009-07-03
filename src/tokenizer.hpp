#ifndef TOKENIZER_HPP
#define TOKENIZER_HPP

#include <list>
#include <string>

class tokenizer
{
    public:
        static void tokenize(std::string &line,
                std::list<std::string> &args, char delim = ' ');
};

inline void tokenizer::tokenize(std::string &line,
        std::list<std::string> &args, char delim)
{
    std::string::size_type pos;
    while ((pos = line.find(delim)) != std::string::npos) {
        if (pos > 0)
            args.push_back(line.substr(0, pos));
        line = line.substr(pos + 1);
    }
    if (!line.empty())
        args.push_back(line);
}

#endif
