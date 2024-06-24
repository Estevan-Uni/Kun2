#ifndef CZPENALTYKICK_H
#define CZPENALTYKICK_H
// header files
#include <skill/PlayerTask.h>
#include <iostream>

class CZPenaltyKick : public CStatedTask {
public:
    CZPenaltyKick();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Skill: ZPenaltyKick\n" << std::endl; }
private:
    bool keeperComeOut();
    bool needChip();
    bool needShoot();
    void recordData();
    bool readData();
    int robotNum;
    int keeperNum;
    bool isFirstTime;
    bool start;
    bool theirKeeperComeOut;  //对方守门员是否出击
    bool theyThreatenAndCower;
    bool achieveGoal;
    bool firstZGET;
    double shootLine;     //我方射门线
    double zgetPower;  // 第一脚zget触球的力度
    double zgetAngle;  // 第一脚zget触球的角度
    double selfPassPower; //自传的力度
    CGeoPoint ZGETPos;  // 第一脚zget触球的位置


};

#endif // CZPenaltyKick_H
