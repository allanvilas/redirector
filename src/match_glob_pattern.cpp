//
// Courtesy by Ariel Marcelo Nigri on 10/16/17.
//

//---------------------------------------------------------------------------
#include <ctype.h>

//-------------------------------------------------------------------------
bool matchGlobPattern(const char *target, const char *pattern)
{
    if (!target)
        return false;
    int c;
	while (*pattern) {
		if (*pattern == '?') {
			if (!*target)
				return false;
			++target;
			++pattern;
		} else if (*pattern == '*') {
			if (!*(++pattern))
				// an asterisk at the end matches anything!
				return true;
			do {
				c = tolower(*target);
				if (c == tolower(*pattern) || *pattern == '?') {
					// para cada primeira letra encontrada
					const char *wp = pattern;
					const char *tinit = target;
					do {
						wp++;
						tinit++;
					} while (*wp && *wp != '*' && (tolower(*wp) == tolower(*tinit) || *wp == '?'));

					// did we get to a good place?
					if (*wp == 0 || *wp == '*') {
						pattern = wp;
						target = tinit;
						break;
					}
				}
				target++;
			} while (c);
		} else if (tolower(*(pattern++)) != tolower(*(target++)))
			return false;
	}
	return (!*pattern && !*target);
}
