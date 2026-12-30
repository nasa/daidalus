/*
 * Copyright (c) 2011-2021 United States Government as represented by
 * the National Aeronautics and Space Administration.  No copyright
 * is claimed in the United States under Title 17, U.S.Code. All Other
 * Rights Reserved.
 */

#include "format.h"
#include "Vect2.h"
#include "Vect3.h"
//#include "Vect4.h"
#include "Util.h"
#include "Triple.h"
#include "Units.h"
#include "Constants.h"
#include <string>
#include <iostream>
#include <sstream>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <clocale>
#include <vector>
#include <map>

namespace larcfm {

using std::string;
using std::endl;
using std::cout;
using std::cerr;
using std::ostream;

string Fmi(int v) {
	std::ostringstream s;
	s << std::fixed << std::noshowpoint << v;
	return s.str();
}

string Fmui(unsigned int v) {
	std::ostringstream s;
	s << std::fixed << std::noshowpoint << v;
	return s.str();
}


string Fmul(unsigned long v) {
	std::ostringstream s;
	s << std::fixed << std::noshowpoint << v;
	return s.str();
}

// remove negative zeros
inline double fm_nz(double v, int precision) {
	if (v < 0.0 && ceil(v*pow(10.0,precision)-0.5) == 0.0)
		return 0.0;
	return v+0.0; // This removes actual negative zeros
}

string Fm2z(double v) {
	std::ostringstream s;
	if (v < 0) {
		s << "-";
		v *= -1.0;
	} else {
		s << "+";
	}
	s.width(2);
	s.precision(0);
	s.fill('0');
	s << std::fixed;
	s << v;
	return s.str();
}

string Fm3z(double v) {
	std::ostringstream s;
	s.width(3);
	s.precision(0);
	s.fill('0');
	s << std::fixed << v;
	return s.str();
}

string Fm0(double v) {
	return FmPrecision(v,0);
}

string Fm1(double v) {
	return FmPrecision(v,1);
}

string Fm2(double v) {
	return FmPrecision(v,2);
}

string Fm3(double v) {
	return FmPrecision(v,3);
}

string Fm4(double v) {
	return FmPrecision(v,4);
}

string Fm6(double v) {
	return FmPrecision(v,6);
}

string Fm8(double v) {
	return FmPrecision(v,8);
}

string Fm12(double v) {
	return FmPrecision(v,12);
}

string Fm16(double v) {
	return FmPrecision(v,16);
}

string FmPrecision(double v) {
	return FmPrecision(v, Constants::get_output_precision());
}

string FmPrecision(double v, int precision) {
  return FmPrecision(v, precision, Constants::get_trailing_zeros());
}

string FmPrecision(double v, int precision, bool includeTrailingZeros) {
	if (ISNAN(v)) {
		return "NaN";
	}
	if (ISINF(v)) {
		string str = "infty";
		if (v < 0) {
			return "-"+str;
		}
		return str;
	}
	std::ostringstream ss;
	ss.precision(precision);
	ss << std::fixed;
	if (precision == 0) {
	  ss << std::noshowpoint;
	} else {
	  ss << std::showpoint;
	}
	ss << fm_nz(v,precision+1);
	std::string str = ss.str();
	if (precision > 0 && !includeTrailingZeros) {
	  std::size_t first=str.find('.');
	  if (first!=std::string::npos) {
	    std::size_t last = str.find_last_not_of('0');
	    if (first == last) {
	      // number has the form xxx.00000
	      str.erase(last+2);
	    } else {
	      str.erase(last+1);
	    }
	  }
	}
	return str;
}

// snprintf and strtod use the decimal point of the current C locale. FmDouble uses '.'.
// Prints v with the format "%.*e" and the given precision, with '.' as the decimal point.
static void fm_print(char* buf, std::size_t size, int precision, double v) {
	std::snprintf(buf, size, "%.*e", precision, v);
	const char* point = std::localeconv()->decimal_point;
	std::size_t n = std::strlen(point);
	if (n == 1 && point[0] == '.') {
		return;
	}
	char* p = std::strstr(buf, point);
	if (p != NULL) {
		*p = '.';
		std::memmove(p + 1, p + n, std::strlen(p + n) + 1);
	}
}

// Reads a number that has '.' as the decimal point.
static double fm_read(const char* buf) {
	std::string s(buf);
	std::size_t dot = s.find('.');
	if (dot != std::string::npos) {
		s.replace(dot, 1, std::localeconv()->decimal_point);
	}
	return std::strtod(s.c_str(), NULL);
}

// buf has the form [-]d.ddde[+-]xx, with the given number of digits. Change buf to
// the decimal with the same number of digits that is one unit in the last digit
// larger in magnitude (up true) or smaller in magnitude (up false). Return its value.
static double fm_other_side(char* buf, int digits, bool up) {
	char* p = buf[0] == '-' ? buf + 1 : buf;
	bool negative = p != buf;
	if (negative) {
		up = !up;
	}
	char* e = std::strchr(p, 'e');
	unsigned long long m = 0;
	for (char* c = p; c < e; c++) {
		if (*c != '.') {
			m = m * 10 + (unsigned long long)(*c - '0');
		}
	}
	int exponent = std::atoi(e + 1);
	unsigned long long low = 1;
	for (int i = 1; i < digits; i++) {
		low *= 10;
	}
	if (up) {
		m++;
		if (m == low * 10) {
			m = low;
			exponent++;
		}
	} else {
		m--;
		if (m < low) {
			m = low * 10 - 1;
			exponent--;
		}
	}
	char tmp[32];
	std::snprintf(tmp, sizeof(tmp), "%llu", m);
	std::snprintf(p, 31 - (p - buf), "%c.%se%+03d", tmp[0], tmp + 1, exponent);
	return fm_read(buf);
}

string FmDouble(double v) {
	if (ISNAN(v)) {
		return "NaN";
	}
	if (ISINF(v)) {
		return v < 0 ? "-Infinity" : "Infinity";
	}
	if (v == 0.0) {
		return std::signbit(v) ? "-0.0" : "0.0";
	}
	// Find the shortest decimal (2 to 17 significant digits) that reads back as v.
	// If two decimals of that length read back, use the one nearer to v. Java uses
	// the same rule. printf rounds correctly, so each try gives the decimal of that
	// length that is nearest to v. When v is a power of two, the decimals that read
	// back are not centered on v. Then the nearest decimal can fail while the
	// decimal of the same length on the other side of v reads back.
	char buf[32];
	for (int digits = 2; digits <= 17; digits++) {
		fm_print(buf, sizeof(buf), digits - 1, v);
		double r = fm_read(buf);
		if (r == v || (digits < 17 && fm_other_side(buf, digits, r < v) == v)) {
			break;
		}
	}
	// buf has the form [-]d.ddde[+-]xx
	string s(buf);
	bool negative = s[0] == '-';
	if (negative) {
		s.erase(0, 1);
	}
	std::size_t e = s.find('e');
	int exponent = std::atoi(s.c_str() + e + 1);
	string mantissa = s.substr(0, 1) + s.substr(2, e - 2);
	while (mantissa.size() > 1 && mantissa[mantissa.size() - 1] == '0') {
		mantissa.erase(mantissa.size() - 1);
	}
	string out;
	double a = std::fabs(v);
	if (a >= 1e-3 && a < 1e7) {
		if (exponent >= 0) {
			std::size_t int_digits = exponent + 1;
			if (mantissa.size() <= int_digits) {
				out = mantissa + string(int_digits - mantissa.size(), '0') + ".0";
			} else {
				out = mantissa.substr(0, int_digits) + "." + mantissa.substr(int_digits);
			}
		} else {
			out = "0." + string(-exponent - 1, '0') + mantissa;
		}
	} else {
		string fraction = mantissa.size() > 1 ? mantissa.substr(1) : "0";
		out = mantissa.substr(0, 1) + "." + fraction + "E" + Fmi(exponent);
	}
	return negative ? "-" + out : out;
}

string FmLead(int i, int minLength) {
	std::ostringstream oss;
	oss.fill('0');
	oss.width(minLength);
	oss << std::fixed << std::noshowpoint << i;
	return oss.str();
}

string Fmb(bool b) {
	if (b) return "true";
	return "false";
}

string bool2str(bool b) {
	if (b) return "true";
	else return "false";
}

string FmPair(const std::pair<int,int>& v) {
	return "("+Fm0(v.first)+","+Fm0(v.second)+")";
}

string FmPair(const std::pair<double,double>& v) {
	return "("+Fm6(v.first)+","+Fm6(v.second)+")";
}

string FmTriple(const Triple<int,int,int>& v) {
	return "("+Fm0(v.first)+","+Fm0(v.second)+","+Fm0(v.third)+")";
}

string FmTriple(const Triple<double,double,double>& v) {
	return "("+Fm6(v.first)+","+Fm6(v.second)+","+Fm6(v.third)+")";
}

string Fobj(const std::vector<int>& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += Fm0(v[i]);
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}

string Fobj(const std::vector<double>& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += Fm4(v[i]);
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}

string Fobj(const std::vector<std::string>& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += v[i];
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}


string Fobj(const std::vector<std::pair<int,int> >& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += FmPair(v[i]);
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}

string Fobj(const std::vector<std::pair<double,double> >& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += FmPair(v[i]);
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}

string Fobj(const std::vector<Triple<int,int,int> >& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += FmTriple(v[i]);
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}

string Fobj(const std::vector<Triple<double,double,double> >& v) {
	string s = "[";
	for (unsigned int i = 0; i < v.size(); i++) {
		s += FmTriple(v[i]);
		if (i < v.size()-1) s += ", ";
	}
	return s+"]";
}

string Fobj(const std::map<std::string,std::string>& v) {
	string s = "[";
	for (std::map<std::string,std::string>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += it->first +"->"+it->second+", ";
	}
	return s+"]";
}

string Fobj(const std::map<int,int>& v) {
	string s = "[";
	for (std::map<int,int>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += Fm0(it->first) +"->"+Fm0(it->second)+", ";
	}
	return s+"]";
}

string Fobj(const std::map<int,std::string>& v) {
	string s = "[";
	for (std::map<int,std::string>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += Fm0(it->first) +"->"+it->second+", ";
	}
	return s+"]";
}


string Fobj(const std::map<std::string,int>& v) {
	string s = "[";
	for (std::map<std::string,int>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += it->first +"->"+Fm0(it->second)+", ";
	}
	return s+"]";
}

string Fobj(const std::map<double,double>& v) {
	string s = "[";
	for (std::map<double,double>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += Fm4(it->first) +"->"+Fm4(it->second)+", ";
	}
	return s+"]";
}

string Fobj(const std::map<double,std::string>& v) {
	string s = "[";
	for (std::map<double,std::string>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += Fm4(it->first) +"->"+it->second+", ";
	}
	return s+"]";
}


string Fobj(const std::map<std::string,double>& v) {
	string s = "[";
	for (std::map<std::string,double>::const_iterator it = v.begin(); it != v.end(); ++it) {
		s += it->first +"->"+Fm4(it->second)+", ";
	}
	return s+"]";
}


std::string list2str(const std::vector<std::string>& l, const std::string& delimiter) {
	string s = "";
	if (l.size() > 0) {
		s+=l[0];
		for (unsigned int i = 1; i < l.size(); ++i) {
			s += delimiter + l[i];
		}
	}
	//fpln(" $$$$ format.list2str: s = "+s);
	return s;
}

/**
 * Print int array
 */
string Farray(int const v[], int sz) {
	string s = "";
	for (int i = 0; i < sz; ++i) {
		s += Fm0(v[i]);
		if (i < sz-1) s += ", ";
	}
	return s;
}

/**
 * Print double array
 */
string Farray(double const v[], int sz) {
	string s = "";
	for (int i = 0; i < sz; i++) {
		s += Fm4(v[i]);
		if (i < sz-1) s += ", ";
	}
	return s;
}

/**
 * Print string array
 */
string Farray(std::string const v[], int sz) {
	string s = "";
	for (int i = 0; i < sz; i++) {
		s += v[i];
		if (i < sz-1) s += ", ";
	}
	return s;
}


string FmVec(const Vect2& v) {
	return "("+Fm16(v.x)+","+Fm16(v.y)+")";
}

string FmVec(const Vect3& v) {
	return "("+Fm16(v.x())+","+Fm16(v.y())+","+Fm16(v.z())+")";
}


string padLeft(const string& s, int n) {
	string pad = "";
	for (size_t i = 0; i < n-s.size(); i++) {
	  pad += " ";
	}

	return pad+s;
}


string padRight(const string& s, int n) {
	string pad = "";
	for (size_t i = 0; i < n-s.size(); i++) {
	  pad += " ";
	}
	return pad+s;
}

void fpln(const string& str) {
	cout << str << endl;
	cout.flush();
}

void fp(const string& str) {
	cout << str;
}

void fpln(ostream* os, const string& str) {
	std::string newline = "\n";
	os->write(str.c_str(),str.size());
	os->write(newline.c_str(),newline.size());
}

void fp(ostream* os, const string& str) {
	os->write(str.c_str(),str.size());
}

void fdln(const string& str) {
	cerr << "$$ERROR$$ " << str << endl;
}

string fsStr(const Vect2& s) {
	return "(" + Units::str("nmi", s.x) + " ," + Units::str("nmi", s.y) + ")";
}

string fsStr(const Vect3& s) {
	return "(" + Units::str("nmi", s.x()) + " ," + Units::str("nmi", s.y()) + " ,"+ Units::str("ft", s.z()) + ")";
}

std::vector<std::string> toStringList(const Vect3& v, const string& unitx, const string& unity, const string& unitz, int precision, bool units) {
	std::vector<std::string> ret; // = new ArrayList<String>(3);
	if (units) {
		ret.push_back(Units::str(unitx, v.x(), precision));
		ret.push_back(Units::str(unity, v.y(), precision));
		ret.push_back(Units::str(unitz, v.z(), precision));
	}
	else {
		ret.push_back(FmPrecision(Units::to(unitx, v.x()), precision));
		ret.push_back(FmPrecision(Units::to(unity, v.y()), precision));
		ret.push_back(FmPrecision(Units::to(unitz, v.z()), precision));
	}
	return ret;
}

string double2PVS(double val) {
	return double2PVS(val,Constants::get_output_precision());
}

string double2PVS(double val, int precision) {
	return FmPrecision(val,precision)+"::ereal";
}


}
