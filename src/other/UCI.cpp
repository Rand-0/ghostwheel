#include "algorithm.hpp"
#include <algorithm>
#include <iterator>
#include <string>
#include <sstream>
#include <vector>

template <typename Out>
void split(const std::string &s, char delim, Out result) 
{
    std::istringstream iss(s);
    std::string item;
    while (std::getline(iss, item, delim)) {
        *result++ = item;
    }
}

std::vector<std::string> split(const std::string &s, char delim) 
{
    std::vector<std::string> elems;
    split(s, delim, std::back_inserter(elems));
    return elems;
}

void remove_extra_whitespaces(const std::string &input, std::string &output)
{
	output.clear();
	unique_copy (input.begin(), input.end(), std::back_insert_iterator<std::string>(output), [](char a,char b){ return isspace(a) && isspace(b);});
}

AI::UCIParams::UCIParams()
{
    input = "";
    output = "";
    error = 0;
}

void AI::UCIParams::pushInput(std::string stream)
{
    remove_extra_whitespaces(stream, input);

    if(!input.size())
        error = -1;
}

void AI::UCI()
{
    std::vector<std::string> comands = split(UCIQuery.input, ' ');

    if(comands[0] == "uci")
    {
        
    }
} 