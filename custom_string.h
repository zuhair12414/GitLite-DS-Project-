#ifndef __STRING_H_
#define __STRING_H_

#include <iostream>
using namespace std;

class String {
private:
	char* str;
	int len;
	int maxLen;
public:
	String() {
		str = new char[2];
		maxLen = 2;
		len = 0;
	}

	String(const String& s) {
		str = new char[2];
		maxLen = 2;
		len = 0;
		int i = 0;
		while (s.str[i] != '\0') {
			pushBack(s.str[i]);
			i++;
		}
	}

	String(const char* c) {
		str = new char[2];
		maxLen = 2;
		len = 0;
		int i = 0;
		while (c[i] != '\0') {
			pushBack(c[i]);
			i++;
		}
	}

	void pushBack(char c) {
		if (len == maxLen - 1) {
			reallocate();
		}
		str[len++] = c;
		str[len] = '\0';
	}

	void reallocate() {
		maxLen *= 2;
		char* newStr = new char[maxLen];
		for (int i = 0; i < len; i++) {
			newStr[i] = str[i];
		}
		//newStr[len] = '\0';
		delete[] str;
		str = newStr;
	}

	void operator=(const char* c) {
		if (len > 0) {
			delete[] str;
			len = 0;
			maxLen = 2;
			str = new char[2];
		}
		int i = 0;
		while (c[i] != '\0') {
			pushBack(c[i]);
			i++;
		}
	}

	void operator=(String& s) {
		if (len > 0) {
			delete[] str;
			len = 0;
			maxLen = 2;
			str = new char[2];
		}
		int i = 0;
		while (s.str[i] != '\0') {
			pushBack(s.str[i++]);
		}
	}

	bool operator==(const char* c) {
		int i = 0;
		while (c[i] != '\0') {
			if (str[i] != c[i]) {
				return false;
			}
			i++;
		}
		if (str[i] != '\0' || c[i] != '\0') {
			return false;
		}
		return true;
	}
	bool operator==(const String& s) {
		if (s.len != len) {
			return false;
		}
		int i = 0;
		while (s.str[i] != '\0') {
			if (str[i] != s.str[i]) {
				return false;
			}
			i++;
		}
		if (str[i] != '\0') {
			return false;
		}
		return true;
	}

	void operator+=(const char* c) {
		int i = 0;
		while (c[i] != '\0') {
			pushBack(c[i++]);
		}
	}

	void operator+=(const char c) {
		pushBack(c);
	}

	void operator+=(const String s) {
		int i = 0;
		while (s.str[i] != '\0') {
			pushBack(s.str[i++]);
		}
	}

	char* getString() {
		char* temp = new char[len + 1];
		for (int i = 0; i < len; ++i) {
			temp[i] = str[i];
		}
		temp[len] = '\0';
		return temp;
	}

	void print() {
		int i = 0;
		while (str[i] != '\0') {
			cout << str[i++];
		}
	}

	char* operator+(const String& s) {
		String temp;
		int i = 0;
		while (str[i] != '\0') {
			temp.pushBack(str[i++]);
		}
		i = 0;
		while (s.str[i] != '\0') {
			temp.pushBack(s.str[i++]);
		}
		return temp.getString();
	}

	int length() {
		return len;
	}
	~String() {
		delete[] str;
	}
	char operator[](int i) {
		if (i < len + 1) {
			return str[i];
		}
		return -1;
	}
	int Stoi(String str) {
		int number = 0;
		int place = 10;
		int i = 0;
		while (str[i] != '\0') {
			number *= place;
			number += str[i++] - '0';
		}
		return number;
	}

	String Itos(int number) {
		if (number == 0) {
			return "0";
		}
		String num;
		while (number > 0) {
			num.pushBack(number % 10 + '0');
			number /= 10;
		}
		String result;
		int i = num.length() - 1;
		int j = 0;
		while (i != -1) {
			result.pushBack(num[i--]);
		}
		return result;
	}
};

#endif // !__STRING_H_
