#ifndef AUTEST_H
#define AUTEST_H
#include "singleton.h"

// C_xxx for recognize conditions, return true or false
// G_xxx for calculate the grade in certain scenes
// H_xxx for other functions that may help

class AuTest
{
public:
    AuTest();
    ~AuTest();
    bool C_LeaderHaveFrare();
    void set_flag(int num, bool value);
    void set_int(int num, int value);
    void set_double(int num, double value);
    bool get_flag(int num);
    int get_int(int num);
    double get_double(int num);
private:
    bool flags[100] = { 0 };
    int  ints[100]  = { 0 };
    double doubles[100] = { 0 };
};

typedef NormalSingleton<AuTest> AUTest;
#endif // AUTEST_H
