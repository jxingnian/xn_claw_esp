/*
 * @Author: xingnian j_xingnian@163.com
 * @Date: 2026-03-21 10:45:35
 * @LastEditors: xingnian j_xingnian@163.com
 * @LastEditTime: 2026-03-21 10:48:44
 * @FilePath: \hello_world\main\hello_world_main.cpp
 * @Description: ESP32 状态机 例程 (C++ 版本)
 */

// C++ 标准头文件
#include <iostream>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// ESP-IDF 相关头文件
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"

// C++ 命名空间（可选，但推荐使用）
using namespace std;

// C++ 风格的主函数（ESP32 依然使用 app_main 作为入口）
extern "C" void app_main(void) 
{
    // C++ cout 输出（也可以保留 printf，两者兼容）
    cout << "Hello world! (C++ version)" << endl;

    /* 打印芯片信息 */
    esp_chip_info_t chip_info;
    uint32_t flash_size;
    esp_chip_info(&chip_info);

    // 组合特征字符串（C++ 风格）
    string chip_features = "";
    if (chip_info.features & CHIP_FEATURE_WIFI_BGN) {
        chip_features += "WiFi/";
    }
    if (chip_info.features & CHIP_FEATURE_BT) {
        chip_features += "BT";
    }
    if (chip_info.features & CHIP_FEATURE_BLE) {
        chip_features += "BLE";
    }
    if (chip_info.features & CHIP_FEATURE_IEEE802154) {
        chip_features += ", 802.15.4 (Zigbee/Thread)";
    }

    // 打印芯片基础信息
    printf("This is %s chip with %d CPU core(s), %s, ",
           CONFIG_IDF_TARGET,
           chip_info.cores,
           chip_features.c_str());

    // 计算芯片版本
    unsigned major_rev = chip_info.revision / 100;
    unsigned minor_rev = chip_info.revision % 100;
    printf("silicon revision v%d.%d, ", major_rev, minor_rev);

    // 获取 Flash 大小（C++ 风格的错误处理）
    esp_err_t flash_ret = esp_flash_get_size(NULL, &flash_size);
    if (flash_ret != ESP_OK) {
        cerr << "Get flash size failed" << endl;  // C++ 错误输出
        return;
    }

    // 打印 Flash 信息
    printf("%" PRIu32 "MB %s flash\n", 
           flash_size / (uint32_t)(1024 * 1024),
           (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");

    // 打印最小可用堆内存
    printf("Minimum free heap size: %" PRIu32 " bytes\n", esp_get_minimum_free_heap_size());

    // 倒计时重启（C++ 循环）
    for (int i = 10; i >= 0; --i) {
        cout << "Restarting in " << i << " seconds..." << endl;
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }

    cout << "Restarting now." << endl;
    fflush(stdout);  // 刷新输出缓冲区
    esp_restart();   // 重启 ESP32
}