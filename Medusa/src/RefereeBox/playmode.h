#ifndef _PLAYMODE_H_
#define _PLAYMODE_H_
#include "referee_commands.h"
enum PlayMode{ 
	PMStop,PMStart,PMHalt,PMReady,
	PMFirstHalf,PMHalfTime,PMSecondHalf,
	PMOverTime1,PMOverTime2,PMPenaltyShootout,
	PMTimeoutYellow,PMTimeoutBlue,PMTimeoutEnd,
	PMCancel,PMGoalYellow,PMGoalBlue,PMSubGoalYellow,PMSubGoalBlue,
	PMYellowCardYellow,PMYellowCardBlue,PMRestart,
	PMKickoffYellow,PMKickoffBlue,PMPenaltyYellow,PMPenaltyBlue,
	PMDirectYellow,PMDirectBlue,PMIndirectYellow,PMIndirectBlue,
    PMBallPlacementYellow,PMBallPlacementBlue,
	PMNone
};
struct PlayModePair{
	PlayModePair(const PlayMode m,const char c, const char* w) : mode(m),ch(c),what(w){ }
	const PlayMode mode;
	const char ch;
	const char* what;
};

const PlayModePair playModePair[] = { 
	PlayModePair( PMStop,				COMM_STOP,				"Stop"				),
	PlayModePair( PMStart,				COMM_START,				"Start"				),
	PlayModePair( PMHalt,				COMM_HALT,				"Halt"				),
	PlayModePair( PMReady,				COMM_READY,				"Ready"				),
	PlayModePair( PMFirstHalf,			COMM_FIRST_HALF,		"First Half"		),
	PlayModePair( PMHalfTime,			COMM_HALF_TIME,			"Half Time"			),
	PlayModePair( PMSecondHalf,			COMM_SECOND_HALF,		"Second Half"		),
	PlayModePair( PMOverTime1,			COMM_OVER_TIME1,		"Over Time 1"		),
	PlayModePair( PMOverTime2,			COMM_OVER_TIME2,		"Over Time 2"		),
	PlayModePair( PMPenaltyShootout,	COMM_PENALTY_SHOOTOUT,	"Penalty Shootout"	),
	PlayModePair( PMTimeoutYellow,		COMM_TIMEOUT_YELLOW,	"Timeout Yellow"	),
	PlayModePair( PMTimeoutBlue,		COMM_TIMEOUT_BLUE,		"Timeout Blue"		),
	PlayModePair( PMTimeoutEnd,			COMM_TIMEOUT_END,		"Timeout End"		),
	PlayModePair( PMCancel,				COMM_CANCEL,			"Cancel"			),
	PlayModePair( PMGoalYellow,			COMM_GOAL_YELLOW,		"Goal Yellow"		),
	PlayModePair( PMGoalBlue,			COMM_GOAL_BLUE,			"Goal Blue"			),
	PlayModePair( PMSubGoalYellow,		COMM_SUBGOAL_YELLOW,	"Sub Goal Yellow"	),
	PlayModePair( PMSubGoalBlue,		COMM_SUBGOAL_BLUE,		"Sub Goal Blue"		),
	PlayModePair( PMYellowCardYellow,	COMM_YELLOWCARD_YELLOW, "Yellow Card Yellow"),
	PlayModePair( PMYellowCardBlue,		COMM_YELLOWCARD_BLUE,	"Yellow Card Blue"	),
	PlayModePair( PMRestart,			COMM_RESTART,			"Restart"			),
	PlayModePair( PMKickoffYellow,		COMM_KICKOFF_YELLOW,	"Kickoff Yellow"	),
	PlayModePair( PMKickoffBlue,		COMM_KICKOFF_BLUE,		"Kickoff Blue"		),
	PlayModePair( PMPenaltyYellow,		COMM_PENALTY_YELLOW,	"Penalty Yellow"	),
	PlayModePair( PMPenaltyBlue,		COMM_PENALTY_BLUE,		"Penalty Blue"		),
	PlayModePair( PMDirectYellow,		COMM_DIRECT_YELLOW,		"Direct Yellow"		),
	PlayModePair( PMDirectBlue,			COMM_DIRECT_BLUE,		"Direct Blue"		),
	PlayModePair( PMIndirectYellow,		COMM_INDIRECT_YELLOW,	"Indirect Yellow"	),
    PlayModePair( PMIndirectBlue,		COMM_INDIRECT_BLUE,		"Indirect Blue"		),
    PlayModePair( PMBallPlacementYellow,COMM_BALL_PLACEMENT_YELLOW,"BallPlacement Yellow"),
    PlayModePair( PMBallPlacementBlue,  COMM_BALL_PLACEMENT_BLUE  ,"BallPlacement Blue"  ),
};

//from ssl_game_event_2019
const std::string eventType[] = {
	"UNKNOWN_GAME_EVENT_TYPE",
    "PREPARED",
    "NO_PROGRESS_IN_GAME",
    "PLACEMENT_FAILED",
    "PLACEMENT_SUCCEEDED",
    "BOT_SUBSTITUTION",
    "TOO_MANY_ROBOTS",
    "BALL_LEFT_FIELD_TOUCH_LINE",
    "BALL_LEFT_FIELD_GOAL_LINE",
    "POSSIBLE_GOAL",
    "GOAL = 8",
    "INDIRECT_GOAL",
    "CHIPPED_GOAL",
    "AIMLESS_KICK",
    "KICK_TIMEOUT",
    "KEEPER_HELD_BALL",
    "ATTACKER_DOUBLE_TOUCHED_BALL",
    "ATTACKER_TOUCHED_BALL_IN_DEFENSE_AREA",
    "ATTACKER_TOUCHED_OPPONENT_IN_DEFENSE_AREA",
    "ATTACKER_TOUCHED_OPPONENT_IN_DEFENSE_AREA_SKIPPED",
    "BOT_DRIBBLED_BALL_TOO_FAR",
    "BOT_KICKED_BALL_TOO_FAST",
    "ATTACKER_TOO_CLOSE_TO_DEFENSE_AREA",
    "BOT_INTERFERED_PLACEMENT",
    "BOT_CRASH_DRAWN",
    "BOT_CRASH_UNIQUE",
    "BOT_CRASH_UNIQUE_SKIPPED",
    "BOT_PUSHED_BOT",
    "BOT_PUSHED_BOT_SKIPPED",
    "BOT_HELD_BALL_DELIBERATELY",
    "BOT_TIPPED_OVER",
    "BOT_TOO_FAST_IN_STOP",
    "DEFENDER_TOO_CLOSE_TO_KICK_POINT",
    "DEFENDER_IN_DEFENSE_AREA_PARTIALLY",
    "DEFENDER_IN_DEFENSE_AREA",
    "MULTIPLE_CARDS",
    "MULTIPLE_PLACEMENT_FAILURES",
    "MULTIPLE_FOULS",
    "UNSPORTING_BEHAVIOR_MINOR",
    "UNSPORTING_BEHAVIOR_MAJOR",
};
#endif
