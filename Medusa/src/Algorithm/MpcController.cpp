// #include "MpcController.h"
// #include <iostream>
// #include <chrono>
// #include <thread>
// #include "parammanager.h"
// #include "staticparams.h"

// using namespace qpOASES;
// namespace{
//     double Q00, Q11, Q22;
//     double R00, R11, R22;
//     double Qf00, Qf11, Qf22;
// }

// // 构造函数：初始化系统模型、权重矩阵、预测矩阵及初步硬约束设置
// MPCController::MPCController(int nx, int nu, int N, double dt)
//     : nx(nx), nu(nu), N(N), dt(dt)
// {
//     ZSS::ZParamManager::instance()->loadParam(Q00, "Mpc/posX", 10);
//     ZSS::ZParamManager::instance()->loadParam(Q11, "Mpc/posY", 10);
//     ZSS::ZParamManager::instance()->loadParam(Q22, "Mpc/theta", 50);
//     ZSS::ZParamManager::instance()->loadParam(R00, "Mpc/vx", 1);
//     ZSS::ZParamManager::instance()->loadParam(R11, "Mpc/vy", 1);
//     ZSS::ZParamManager::instance()->loadParam(R22, "Mpc/w", 5);
//     ZSS::ZParamManager::instance()->loadParam(Qf00, "Mpc/FinalposX", 20);
//     ZSS::ZParamManager::instance()->loadParam(Qf11, "Mpc/FinalposY", 20);
//     ZSS::ZParamManager::instance()->loadParam(Qf22, "Mpc/Finaltheta", 100);
//     // 系统模型：采用简单积分器形式
//     // 这里设定 A 为单位矩阵，B 为 dt * 单位矩阵
//     A = Eigen::MatrixXd::Identity(nx, nx);
//     B = dt * Eigen::MatrixXd::Identity(nx, nu);

//     // 分配预测矩阵大小（整个预测时域内的状态和控制映射）
//     A_bar = Eigen::MatrixXd::Zero(nx * N, nx);
//     B_bar = Eigen::MatrixXd::Zero(nx * N, nu * N);

//     // ---------------------------
//     // 权重矩阵参数配置
//     // ---------------------------
//     // 对于状态（机器人坐标系下：[x, y, θ]），设置权重：
//     // 位置（x, y）：权重10，朝向θ：权重50
//     Q  = Eigen::MatrixXd::Zero(nx, nx);
//     Q(0,0) = Q00; Q(1,1) = Q11; Q(2,2) = Q22;
    
//     // 终端状态权重（更严格要求，特别确保终点速度为0）：位置权重加倍，朝向权重加大至100
//     Qf = Eigen::MatrixXd::Zero(nx, nx);
//     Qf(0,0) = Qf00; Qf(1,1) = Qf11; Qf(2,2) = Qf22;

//     // 控制输入为 [v_x, v_y, r]，其中角速度 r 权重较高以保证其优先执行
//     R  = Eigen::MatrixXd::Zero(nu, nu);
//     R(0,0) = R00; R(1,1) = R11; R(2,2) = R22;

//     // 分配叠加权重矩阵大小
//     Q_bar = Eigen::MatrixXd::Zero(nx * N, nx * N);
//     R_bar = Eigen::MatrixXd::Zero(nu * N, nu * N);

//     // ---------------------------
//     // 初步硬约束配置（单步控制输入上下界）
//     // 设定：横向速度 v_x 范围 [-1.5, 1.5] m/s, 纵向速度 v_y [-1.0, 1.0] m/s, 角速度 r [-0.5, 0.5] rad/s
//     // 这些约束会复制到每个预测步上
//     // lb = Eigen::VectorXd::Zero(nu * N);
//     // ub = Eigen::VectorXd::Zero(nu * N);
//     // for (int i = 0; i < N; i++) {
//     //     lb(i*nu + 0) = -1.5;   ub(i*nu + 0) = 1.5;  // 横向速度
//     //     lb(i*nu + 1) = -1.0;   ub(i*nu + 1) = 1.0;  // 纵向速度
//     //     lb(i*nu + 2) = -0.5;   ub(i*nu + 2) = 0.5;  // 角速度
//     // }

//     // 预先构建预测矩阵和权重矩阵
//     buildPredictionMatrices();
//     constructWeightMatrices();
// }

// // 构建预测矩阵 A_bar 和 B_bar，将初始状态与控制序列映射到预测时域状态序列
// void MPCController::buildPredictionMatrices() {
//     for (int i = 0; i < N; i++) {
//         // A_bar的第i个块为 A^(i+1)
//         A_bar.block(i * nx, 0, nx, nx) = A.pow(i + 1);
//         for (int j = 0; j <= i; j++) {
//             // B_bar中对应块为 A^(i-j) * B
//             B_bar.block(i * nx, j * nu, nx, nu) = A.pow(i - j) * B;
//         }
//     }
// }

// // 构造叠加的权重矩阵 Q_bar 和 R_bar
// void MPCController::constructWeightMatrices() {
//     for (int i = 0; i < N - 1; i++) {
//         Q_bar.block(i * nx, i * nx, nx, nx) = Q;
//         R_bar.block(i * nu, i * nu, nu, nu) = R;
//     }
//     // 终端状态权重采用 Qf
//     Q_bar.block((N - 1) * nx, (N - 1) * nx, nx, nx) = Qf;
// }

// // 构建QP问题的Hessian矩阵 H = B_bar' * Q_bar * B_bar + R_bar
// void MPCController::constructHessian() {
//     H = B_bar.transpose() * Q_bar * B_bar + R_bar;
// }

// // 设置硬约束上下界（由用户提供具体参数）
// void MPCController::setConstraints(const Eigen::VectorXd& lower, const Eigen::VectorXd& upper) {
//     if (lower.size() == nu * N && upper.size() == nu * N) {
//         lb = lower;
//         ub = upper;
//     } else {
//         std::cerr << "Constraint vector size mismatch!" << std::endl;
//     }
// }

// // 求解MPC问题：给定当前状态 x0 与参考轨迹 X_ref（由梯形规划生成，满足终点速度为0），求解QP得到最优控制序列
// Eigen::VectorXd MPCController::solveMPC(const Eigen::VectorXd& x0, const Eigen::VectorXd& X_ref) {
//     // 构造Hessian矩阵
//     constructHessian();

//     // 线性项： g = B_bar' * Q_bar * (A_bar * x0 - X_ref)
//     Eigen::VectorXd g = B_bar.transpose() * Q_bar * (A_bar * x0 - X_ref);

//     int nVar = nu * N; // 决策变量总数

//     // 将H和g转换为qpOASES要求的数组格式
//     std::vector<double> H_qp(nVar * nVar);
//     std::vector<double> g_qp(nVar);
//     for (int i = 0; i < nVar; i++) {
//         g_qp[i] = g(i);
//         for (int j = 0; j < nVar; j++) {
//             H_qp[i * nVar + j] = H(i, j);
//         }
//     }

//     // 初始化qpOASES求解器（无不等式约束，硬约束由变量上下界给出）
//     QProblem qp(nVar, 0);
//     Options options;
//     options.printLevel = PL_NONE;
//     qp.setOptions(options);

//     int nWSR = 100; // 最大工作集迭代次数
//     returnValue ret = qp.init(H_qp.data(), g_qp.data(), nullptr,
//                               lb.data(), ub.data(), nullptr, nullptr, nWSR);

//     if (ret != SUCCESSFUL_RETURN) {
//         std::cerr << "QP solver failed to converge!" << std::endl;
//         last_U_opt = Eigen::VectorXd::Zero(nu * N);  // 确保 last_U_opt 具有正确的维度
//         return Eigen::VectorXd::Zero(nu);
//     }

//     // 获取最优控制序列
//     std::vector<double> U_opt(nVar);
//     qp.getPrimalSolution(U_opt.data());

//     // 返回控制序列中第一步的控制输入
//     Eigen::VectorXd u_cmd(nu);
//     for (int i = 0; i < nu; i++) {
//         u_cmd(i) = U_opt[i];
//     }

//     // 存储完整控制序列供调试使用
//     last_U_opt = Eigen::Map<Eigen::VectorXd>(U_opt.data(), nVar);

//     std::cout << "last_U_opt size: " << last_U_opt.size() << std::endl;
//     std::cout << "last_U_opt: " << last_U_opt.transpose() << std::endl;

//     return u_cmd;
// }

// Eigen::VectorXd MPCController::getPredictedStateSequence(const Eigen::VectorXd& x0) {
//     // 计算预测状态序列： X_pred = A_bar * x0 + B_bar * last_U_opt
//     return A_bar * x0 + B_bar * last_U_opt;
// }
