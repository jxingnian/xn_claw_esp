/**
 ******************************************************************************
 * @file        : main.cpp
 * @brief       : 简单状态机示例
 * @author      : Jacques Supcik <jacques@supcik.net>
 * @date        : 8 July 2024
 ******************************************************************************
 * @copyright   : Copyright (c) 2024 Jacques Supcik
 * @attention   : SPDX-License-Identifier: MIT
 ******************************************************************************
 * @details
 *
 * 本示例展示了一个最基础的状态机用法：
 * - 定义状态机上下文；
 * - 继承 StateMachine 实现自定义状态机；
 * - 继承 State 实现具体状态；
 * - 在运行循环中周期性调用 Step() 推动状态机执行。
 *
 * 该示例包含两个状态：
 * - InitState：初始化状态，进入后将上下文 id 设为 0，
 *              并在下一次 Step() 时切换到 IdleState；
 * - IdleState：空闲状态，进入后将上下文 id 设为 1，
 *              后续保持空闲不再切换。
 *
 * 适合作为：
 * - 状态机框架入门示例；
 * - ESP-IDF 环境下状态机最小运行样例；
 * - 自定义状态/状态机派生类的参考模板。
 *
 ******************************************************************************
 */

#include "esp_log.h"
#include "state_machine.hpp"

/// 日志标签，用于 ESP_LOGx 输出。
const char* kTag = "state_machine (example)";

extern "C" {
/**
 * @brief ESP-IDF 应用入口函数。
 */
void app_main(void);
}

/**
 * @brief 示例状态机运行上下文。
 *
 * 用于在状态之间共享数据。
 * 在实际项目中，这里通常会放置：
 * - 设备运行标志；
 * - 传感器数据；
 * - 通信状态；
 * - 控制参数等。
 */
typedef struct context {
    /// 示例字段，用于记录当前状态写入的值。
    int id;
} context;

// State machine declaration (must be declared before states)

/**
 * @brief 自定义状态机类。
 *
 * 继承自基础 StateMachine，并扩展：
 * - 对共享上下文的访问；
 * - 状态注册逻辑；
 * - 启动逻辑；
 * - 状态切换钩子逻辑。
 */
class MyStateMachine : public StateMachine {
   public:
    /**
     * @brief 构造函数。
     * @param[in] ctx 指向共享上下文的指针。
     */
    MyStateMachine(context* ctx);

    /**
     * @brief 启动状态机。
     *
     * 将状态机切换到初始状态 `kInit`。
     */
    void Start();

    /**
     * @brief 状态切换钩子函数。
     *
     * 该函数会在状态切换过程中被调用，
     * 用于输出当前状态与目标状态的调试信息。
     */
    void SwitchToHook();

    /// 指向共享上下文的指针。
    context* ctx_;
};

// States implementation

/**
 * @brief 状态 ID 枚举。
 *
 * 用于给每个状态分配唯一标识，并在状态机内部进行注册和切换。
 */
enum states {
    kInit, ///< 初始化状态
    kIdle  ///< 空闲状态
};

/**
 * @brief 自定义状态基类。
 *
 * 在基础 State 之上增加了一个便捷接口 `machine()`，
 * 方便将 `machine_` 安全转换为 `MyStateMachine*`，
 * 从而访问自定义状态机中的上下文和接口。
 */
class MyState : public State {
   public:
    /**
     * @brief 构造函数。
     * @param[in] name 状态名称。
     * @param[in] machine 所属状态机指针。
     */
    MyState(const string& name, MyStateMachine* machine) : State(name, machine) {}

    /**
     * @brief 获取派生后的状态机指针。
     * @return `MyStateMachine*`
     */
    MyStateMachine* machine() { return static_cast<MyStateMachine*>(machine_); }
};

/**
 * @brief 初始化状态。
 *
 * 状态行为：
 * - Enter(): 进入时记录日志，并将上下文 id 设为 0；
 * - Step(): 下一次调度时切换到 IdleState；
 * - Exit(): 当前示例中无额外退出动作。
 */
class InitState : public MyState {
   public:
    /**
     * @brief 构造函数。
     * @param[in] machine 所属状态机指针。
     */
    InitState(MyStateMachine* machine) : MyState("init", machine) {}

    /**
     * @brief 进入状态时调用。
     *
     * 在这里执行初始化状态的进入逻辑。
     */
    void Enter() override {
        ESP_LOGI(kTag, "Entering InitState");
        machine()->ctx_->id = 0;
    }

    /**
     * @brief 退出状态时调用。
     *
     * 当前示例中无需额外清理逻辑。
     */
    void Exit() override {}

    /**
     * @brief 状态周期执行函数。
     *
     * 在第一次执行时将状态机切换到 `kIdle`。
     */
    void Step() override { machine_->SwitchTo(kIdle); }
};

/**
 * @brief 空闲状态。
 *
 * 状态行为：
 * - Enter(): 进入时记录日志，并将上下文 id 设为 1；
 * - Step(): 保持空闲，不做状态切换；
 * - Exit(): 当前示例中无额外退出动作。
 */
class IdleState : public MyState {
   public:
    /**
     * @brief 构造函数。
     * @param[in] machine 所属状态机指针。
     */
    IdleState(MyStateMachine* machine) : MyState("idle", machine) {}

    /**
     * @brief 进入状态时调用。
     *
     * 在这里执行空闲状态的进入逻辑。
     */
    void Enter() override {
        ESP_LOGI(kTag, "Entering IdleState");
        machine()->ctx_->id = 1;
    }

    /**
     * @brief 退出状态时调用。
     *
     * 当前示例中无需额外清理逻辑。
     */
    void Exit() override {}

    /**
     * @brief 状态周期执行函数。
     *
     * 空闲状态下不执行任何额外逻辑，也不触发状态切换。
     */
    void Step() override {}
};

/**
 * @brief MyStateMachine 构造函数实现。
 * @param[in] ctx 指向共享上下文的指针。
 *
 * @details
 * 在构造时完成：
 * - 基类初始化；
 * - 保存上下文指针；
 * - 注册所有状态对象。
 *
 * @note
 * 当前示例直接使用 `new` 创建状态对象，并交由状态机管理。
 */
MyStateMachine::MyStateMachine(context* ctx) : StateMachine(), ctx_(ctx) {
    RegisterState(kInit, new InitState(this));
    RegisterState(kIdle, new IdleState(this));
}

/**
 * @brief 启动状态机。
 *
 * 将当前状态切换到初始状态 `kInit`。
 */
void MyStateMachine::Start() { SwitchTo(kInit); }

/**
 * @brief 状态切换钩子函数实现。
 *
 * 在状态切换时打印“从哪个状态切换到哪个状态”，
 * 便于观察状态机运行过程。
 */
void MyStateMachine::SwitchToHook() {
    ESP_LOGI(kTag,
             "Switching from %s to %s",
             ThisState(prevStateId_)->name_.c_str(),
             ThisState(nextStateId_)->name_.c_str());
}

/**
 * @brief 应用主入口。
 *
 * 运行流程：
 * 1. 创建上下文对象；
 * 2. 创建状态机；
 * 3. 启动状态机；
 * 4. 在无限循环中周期性调用 Step() 驱动状态机执行。
 */
void app_main(void) {
    /// 创建共享上下文。
    context ctx;

    /// 创建状态机并绑定上下文。
    MyStateMachine machine(&ctx);

    /// 启动状态机，进入初始状态。
    machine.Start();

    /// 主循环：周期性驱动状态机运行。
    while (true) {
        machine.Step();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}