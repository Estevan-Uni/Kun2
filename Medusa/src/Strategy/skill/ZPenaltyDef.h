#ifndef CZPENALTYDEF_H
#define CZPENALTYDEF_H

#include <skill/PlayerTask.h>

class CZPenaltyDef : public CStatedTask{
public:
    CZPenaltyDef();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
protected:
    virtual void toStream(std::ostream& os) const { os << "Goalie 2018"; }
private:
};

#endif // __Z_GOALIE_H_
