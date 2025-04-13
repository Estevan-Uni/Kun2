// #ifndef MPC_CONTROLLER_H
// #define MPC_CONTROLLER_H

// #include <Eigen/Dense>
// #include <unsupported/Eigen/MatrixFunctions>
// #include <qpOASES.hpp>
// #include <vector>

// /*
//  * MPCController类：用于构建MPC控制器
//  * 主要功能：
//  *  - 初始化系统和预测矩阵（A_bar, B_bar）
//  *  - 构造加权矩阵（Q_bar, R_bar）
//  *  - 构建QP问题的Hessian矩阵
//  *  - 求解QP获得控制输入（solveMPC）
//  *  - 设置硬约束参数（setConstraints）
//  */
// class MPCController {
// public:
//     // 系统维度和控制时域参数
//     const int nx;    // 状态维度（例如：位置、朝向、速度、角速度）
//     const int nu;    // 控制输入维度（机器人坐标系下：横向速度、纵向速度、角速度）
//     const int N;     // 预测步数
//     const double dt; // 控制周期（秒），70Hz时 dt≈0.0143

//     // 系统模型矩阵（运动学模型：积分器）
//     Eigen::MatrixXd A;
//     Eigen::MatrixXd B;

//     // 预测矩阵：将初始状态与控制序列映射到预测状态序列
//     Eigen::MatrixXd A_bar;
//     Eigen::MatrixXd B_bar;

//     // 单步权重矩阵（根据需求设定）
//     Eigen::MatrixXd Q;  // 状态误差权重
//     Eigen::MatrixXd R;  // 控制输入权重
//     Eigen::MatrixXd Qf; // 终端状态权重

//     // 时域内叠加的权重矩阵
//     Eigen::MatrixXd Q_bar;
//     Eigen::MatrixXd R_bar;

//     // QP问题的Hessian矩阵
//     Eigen::MatrixXd H;

//     // 硬约束：控制输入（及加速度间接约束）上下界，尺寸为 (nu * N)
//     Eigen::VectorXd lb;
//     Eigen::VectorXd ub;

//     // 存储最新求解的控制输入序列（完整的 U_opt）
//     Eigen::VectorXd last_U_opt;

//     // 构造函数：初始化维度、采样周期和默认矩阵，并设定初始参数
//     MPCController(int nx, int nu, int N, double dt);

//     // 初始化系统模型和预测矩阵（A, B, A_bar, B_bar）
//     void buildPredictionMatrices();

//     // 构造叠加权重矩阵 Q_bar 和 R_bar
//     void constructWeightMatrices();

//     // 构建QP问题的Hessian矩阵 H = B_bar' * Q_bar * B_bar + R_bar
//     void constructHessian();

//     // 设置硬约束上下界（参数由用户确定，如横向/纵向速度和角速度范围）
//     void setConstraints(const Eigen::VectorXd& lower, const Eigen::VectorXd& upper);

//     // 求解MPC问题：给定当前状态 x0 与参考轨迹 X_ref（应由梯形规划生成），返回最优控制序列中第一段控制输入
//     Eigen::VectorXd solveMPC(const Eigen::VectorXd& x0, const Eigen::VectorXd& X_ref);

//     // 返回预测状态序列 X_pred = A_bar * x0 + B_bar * last_U_opt
//     Eigen::VectorXd getPredictedStateSequence(const Eigen::VectorXd& x0);
// };

// #endif // MPC_CONTROLLER_H
