/* 
 * string_util - String utilities available in Java that we want (or
 *               we want an easier interface to) in C++
 *
 * Contact: Jeff Maddalon (j.m.maddalon@nasa.gov), Cesar Munoz, George Hagen
 *
 * Copyright (c) 2011-2021 United States Government as represented by
 * the National Aeronautics and Space Administration.  No copyright
 * is claimed in the United States under Title 17, U.S.Code. All Other
 * Rights Reserved.
 */

#include "string_util.h"
#include "format.h"
#include <string>
#include <vector>
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <string.h>
#include <regex>
#if !defined(_MSC_VER)
#include <regex.h>
#endif


namespace larcfm {

using std::string;
using std::vector;

// Same result as Java's str.split("[" + delimiters + "]+"), that is, a split at each run
// of delimiter characters:
// - a run of delimiters at the start gives an empty first field;
// - if str has no delimiter, the result is str alone (also when str is empty);
// - empty fields at the end are removed.
vector<string> split(const string& str,const string& delimiters) {
	vector<string> tokens;
	string::size_type start = 0;
	string::size_type pos = str.find_first_of(delimiters, start);
	if (pos == string::npos) {
		tokens.push_back(str);
		return tokens;
	}
	while (pos != string::npos) {
		tokens.push_back(str.substr(start, pos - start));
		start = str.find_first_not_of(delimiters, pos);
		if (start == string::npos) {
			start = str.size();
			break;
		}
		pos = str.find_first_of(delimiters, start);
	}
	tokens.push_back(str.substr(start));
	while (!tokens.empty() && tokens.back().empty()) {
		tokens.pop_back();
	}
	return tokens;
}

vector<string> split_empty(const string& str,const string& delimiters) {
	vector<string> tokens;
	string::size_type lastPos = 0; //str.find_first_not_of(delimiters, 0);
	string::size_type pos     = str.find_first_of(delimiters, lastPos);
	while (string::npos != pos) {
		//fpln(" www "+str.substr(lastPos, pos - lastPos));
		if (pos == lastPos) {
			tokens.push_back("");
		} else {
			tokens.push_back(str.substr(lastPos, pos - lastPos));
		}
		lastPos = pos+1;
		pos = str.find_first_of(delimiters, lastPos);
	}
	if (lastPos != str.size()) {
		tokens.push_back(str.substr(lastPos, str.size() - lastPos));
	}
	if (lastPos == str.size()) {
		tokens.push_back("");
	}
	return tokens;
}

vector<string> split_string_empty(const string& str,const string& delimiter) {
	vector<string> tokens;
	if (delimiter.empty()) {
		// Same result as Java's str.split("", -1): one field for each character, then
		// an empty field at the end. An empty str gives one empty field.
		for (string::size_type i = 0; i < str.size(); i++) {
			tokens.push_back(str.substr(i, 1));
		}
		tokens.push_back("");
		return tokens;
	}
	string::size_type lastPos = 0; //str.find_first_not_of(delimiters, 0);
	string::size_type pos     = str.find(delimiter, lastPos);
	while (string::npos != pos) {
		//fpln(" www "+str.substr(lastPos, pos - lastPos));
		if (pos == lastPos) {
			tokens.push_back("");
		} else {
			tokens.push_back(str.substr(lastPos, pos - lastPos));
		}
		lastPos = pos+delimiter.size();
		pos = str.find(delimiter, lastPos);
	}
	if (lastPos != str.size()) {
		tokens.push_back(str.substr(lastPos, str.size() - lastPos));
	}
	if (lastPos == str.size()) {
		tokens.push_back("");
	}
	return tokens;
}


// Rewrite the anchors of an ECMAScript expression so that they mean what they mean in
// a Java expression (without MULTILINE):
// - '$' matches at the end, and also before a line terminator (\n, \r or \r\n) at the end.
//   Java does not match '$' between the \r and the \n of a final \r\n: endsWithCrLf tells
//   that the string ends with \r\n, so that the rewrite can leave out that position.
// - '^' matches only at the start of the whole string. When atStart is false, the search
//   begins after the start, so '^' must not match: it becomes an expression that never matches.
// A '^' or '$' after a backslash or in a character class is not an anchor and does not change.
static string java_anchors(const string& rgx, bool atStart, bool endsWithCrLf) {
	string out;
	bool inClass = false;
	for (string::size_type i = 0; i < rgx.size(); i++) {
		const char c = rgx[i];
		if (c == '\\' && i + 1 < rgx.size()) {
			out += c;
			out += rgx[++i];
		} else if (inClass) {
			out += c;
			if (c == ']') {
				inClass = false;
			}
		} else if (c == '[') {
			out += c;
			inClass = true;
		} else if (c == '$') {
			out += endsWithCrLf ? "(?=(?:\\r\\n)?$)" : "(?=[\\n\\r]?$)";
		} else if (c == '^' && !atStart) {
			out += "(?!)";
		} else {
			out += c;
		}
	}
	return out;
}

// True if rgx has '\b' or '\B'. (In a character class, "\b" is a backspace: this
// function also says true then. That costs time, but the result stays correct.)
static bool has_word_boundary(const string& rgx) {
	for (string::size_type i = 0; i + 1 < rgx.size(); i++) {
		if (rgx[i] == '\\') {
			if (rgx[i + 1] == 'b' || rgx[i + 1] == 'B') {
				return true;
			}
			i++;
		}
	}
	return false;
}

// True if rgx matches the empty string at the end of s (s is not empty), after the last
// character of s. regex_search cannot tell this with all libraries: when libc++ tries a
// match at the end of the range, it does not look at the character before it, so '\b'
// does not match at the end and '\B' can match there. This search starts at the last
// character and consumes it first.
static bool matches_empty_at_end(const string& s, const string& rgx) {
	const std::regex lastAndRgx("[\\s\\S](?:" + rgx + ")");
	const string::size_type from = s.size() - 1;
	std::regex_constants::match_flag_type flags = std::regex_constants::match_continuous;
	if (from > 0) {
		flags |= std::regex_constants::match_prev_avail;
	}
	std::smatch m;
	return std::regex_search(s.begin() + from, s.end(), m, lastAndRgx, flags);
}

// Same result as Java's s.split(rgx_str, limit), that is, Pattern.split(s, limit):
// - each match of the regular expression ends a field;
// - a zero-width match at the start of s does not give an empty first field;
// - after a zero-width match, the next search starts one character later;
// - if nothing matches, the result is s alone (also when s is empty);
// - if limit > 0, there are at most limit fields, and the last field is the
//   rest of s, from the end of the last match that was used;
// - if limit is 0, empty fields at the end are removed;
// - if limit < 0, all the fields are kept.
// The regular expression uses the ECMAScript grammar of std::regex. For the
// expressions that both grammars accept with the same meaning, the fields are
// the same as in Java. A malformed expression throws std::regex_error, as Java
// throws PatternSyntaxException.
vector<string> split_regex(const string& s, const string& rgx_str, int limit) {
	const bool endsWithCrLf = s.size() >= 2 && s.compare(s.size() - 2, 2, "\r\n") == 0;
	const std::regex rgxAtStart(java_anchors(rgx_str, true, endsWithCrLf)); // for the search from index 0
	const string rgxLaterStr = java_anchors(rgx_str, false, endsWithCrLf);
	const std::regex rgxLater(rgxLaterStr);  // for the searches after index 0
	// With '\b' or '\B', the search does not decide a match at the end of s (see matches_empty_at_end).
	const bool checkEnd = s.size() > 0 && has_word_boundary(rgx_str);
	const bool limited = limit > 0;
	const string::size_type maxFields = limited ? static_cast<string::size_type>(limit) : 0;
	vector<string> elems;
	const string::size_type length = s.size();
	string::size_type index = 0;                // start of the next field
	string::size_type prevStart = string::npos; // previous match (none yet)
	string::size_type prevEnd = 0;
	for (;;) {
		string::size_type from = prevEnd;
		if (from == prevStart) {
			from++; // the previous match was empty
		}
		if (from > length) {
			break;
		}
		std::smatch m;
		// After index 0, '\b' must see the character before 'from' (match_prev_avail), as in Java.
		const bool atStart = (from == 0);
		const std::regex_constants::match_flag_type flags =
				atStart ? std::regex_constants::match_default : std::regex_constants::match_prev_avail;
		bool found = std::regex_search(s.begin() + from, s.end(), m, atStart ? rgxAtStart : rgxLater, flags);
		string::size_type mStart = found ? from + m.position(0) : length;
		string::size_type mEnd = found ? mStart + m.length(0) : length;
		if (checkEnd && (!found || mStart == length)) {
			// a match at the end, if any, is empty: matches_empty_at_end decides it
			found = matches_empty_at_end(s, rgxLaterStr);
			mStart = length;
			mEnd = length;
		}
		if (!found) {
			break;
		}
		prevStart = mStart;
		prevEnd = mEnd;
		if (!limited || elems.size() + 1 < maxFields) {
			if (index == 0 && mStart == 0 && mEnd == 0) {
				continue; // no empty first field for a zero-width match at the start
			}
			elems.push_back(s.substr(index, mStart - index));
			index = mEnd;
		} else {
			// the last field: the rest of s
			elems.push_back(s.substr(index));
			index = mEnd;
			break;
		}
	}
	if (index == 0) {
		return vector<string>(1, s);
	}
	if (!limited || elems.size() < maxFields) {
		elems.push_back(s.substr(index));
	}
	if (limit == 0) {
		while (!elems.empty() && elems.back().empty()) {
			elems.pop_back();
		}
	}
	return elems;
}

vector<string> split_regex(const string& s, const string& rgx_str) {
	return split_regex(s, rgx_str, 0);
}


#if defined(_MSC_VER)
bool matches(const string& s, const string& rgx_str) {
	std::regex rgx(rgx_str);
	return regex_match(s, rgx);
}

#else
	bool matches(const string& s, const string& rgx_str) {
		int reti;
		regex_t rgx;
		reti = regcomp(&rgx, rgx_str.c_str(), REG_EXTENDED);
		if (reti != 0) {
			fdln("Could not compile regex\n");
		}
		/* Execute regular expression */
		regmatch_t matchptr[1];
		const char* cstr = s.c_str();
		reti = regexec(&rgx, cstr, 1, matchptr, 0);
		regfree(&rgx);
		return (reti != REG_NOMATCH);
	}
#endif

	string substring(const string& s, int begin, int end){
		int len = static_cast<int>(s.length());
		end = (end < len) ? end : s.length();
		if (begin < end && begin >= 0) {
			return s.substr(begin,end-begin);
		} else {
			return "";
		}
	}

	string substring(const string& s, int begin){
		return substring(s, begin, static_cast<int>(s.length()));
	}

	void trim(string& s, const string& drop){
		s.erase(s.find_last_not_of(drop)+1);
		s.erase(0,s.find_first_not_of(drop));
	}

	std::string trimCopy(const string& s, const string& drop){
		std::string tmp(s);
		trim(tmp, drop);
		return tmp;
	}

	string toLowerCase(const string& strToConvert) {//change each element of the string to lower case
		string nstr;
		nstr.resize(strToConvert.size());

		for(unsigned int i=0;i<strToConvert.size();i++)  {
			nstr[i] = static_cast<char>(tolower(strToConvert[i]));
		}
		return nstr;  //return the converted string
		

	}

	string toUpperCase(const string& strToConvert) {//change each element of the string to upper case
		string nstr;
		nstr.resize(strToConvert.size());

		for(unsigned int i=0;i<strToConvert.size();i++)  {
			nstr[i] = static_cast<char>(toupper(strToConvert[i]));
		}
		return nstr;  //return the converted string

	}

	bool equals(const string& s1, const string& s2) {
		return (s1.compare(s2) == 0);
	}

	bool equalsIgnoreCase(const string& s1, const string& s2) {
		return (toLowerCase(s1).compare(toLowerCase(s2)) == 0);
	}

	void replace(std::string& s, char c1, char c2) {
		std::replace(s.begin(), s.end(), c1, c2);
	}

	std::string replace(const std::string& s, const std::string& s1, const std::string& s2) {
		int i = 0;
		std::string ss = s;
		while ((i = ss.find( s1, i )) != (int) std::string::npos) {
			// std::string::replace() does not insert the new string, it only overwrites the existing string.  This is not the same as the java behavior
			std::string s_a = ss.substr(0, i); // part before the string to be replaced
			std::string s_c = ss.substr(i+s1.size()); // part after the string to be replaced
			ss = s_a + s2 + s_c;
			i += s2.size();
		}
		return ss;
	}

	bool contains(const std::vector<std::string>& v, const std::string& s) {
		for(int i = 0; i < (int) v.size(); i++) {
			if (equals(v[i],s)) return true;
		}
		return false;
	}

	bool contains(const std::string& str, const std::string& sub) {
		return str.find(sub) != string::npos;
	}

	bool startsWith(const std::string& str, const std::string& prefix) {
		return str.substr(0,prefix.length()).compare(prefix) == 0;
	}

	bool endsWith(const std::string& str, const std::string& suffix) {
		return suffix.length() <= str.length() && str.substr(str.length() - suffix.length()).compare(suffix) == 0;
	}


	int parseInt(const std::string& str) {
		//the C++11 version: return std::stoi(str);
		std::istringstream buffer(str);
		int value;
		buffer >> value;
		return value;
	}

 	/** simple dir name of a path including folder separator */
  	std::string dir_filename(const std::string& path) {
		if (path.empty()) {
			return path;
		}
		size_t pos = path.find_last_of("/\\");
		return pos == std::string::npos ? "" : path.substr(0,pos+1);
  	}

	/** simple base name of a path with or without extension (ext) */
  	std::string base_filename(const std::string& path, bool ext) {
		if (path.empty()) {
			return path;
		}
    	size_t pos = path.find_last_of("/\\");
    	std::string base = pos == std::string::npos ? path : path.substr(pos+1);
    	if (ext) {
			return base;
		} else {
      		pos = base.find_last_of(".");
      		return pos == std::string::npos ? base : base.substr(0,pos);  
   		}
	}

	/** simple extension of a path (including ".") */
  	std::string ext_filename(const std::string& path) {
		if (path.empty()) {
			return path;
		}
    	std::string base = base_filename(path,true);
		size_t pos = base.find_last_of(".");
		return pos == std::string::npos ? "" : base.substr(pos);
  	}

}
