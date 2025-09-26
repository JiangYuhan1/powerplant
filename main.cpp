#include <iostream>
#include "coal_silo_model.h"
#include <thread>
#include <chrono>

int main() {
    std::cout << "=== 火力发电厂上煤系统测试程序 ===" << std::endl;
    
    // 创建发电厂实例
    PowerPlant powerPlant("测试电厂", 500.0); // 500吨原煤仓容量
    
    // 向煤场添加煤种
    std::cout << "\n1. 向煤场添加煤种..." << std::endl;
    
    // 向1号煤场添加煤
    std::shared_ptr<Coal> coal1 = std::make_shared<Coal>("烟煤", CoalQuality{24000, 25.0, 1.5, 1200}, 1000.0);
    std::shared_ptr<Coal> coal2 = std::make_shared<Coal>("无烟煤", CoalQuality{28000, 10.0, 0.8, 1400}, 800.0);
    powerPlant.getCoalYard(0)->addCoalType(coal1);
    powerPlant.getCoalYard(0)->addCoalType(coal2);
    
    // 向2号煤场添加煤
    std::shared_ptr<Coal> coal3 = std::make_shared<Coal>("褐煤", CoalQuality{18000, 45.0, 0.5, 1100}, 1200.0);
    std::shared_ptr<Coal> coal4 = std::make_shared<Coal>("洗混煤", CoalQuality{22000, 30.0, 1.2, 1150}, 900.0);
    powerPlant.getCoalYard(1)->addCoalType(coal3);
    powerPlant.getCoalYard(1)->addCoalType(coal4);
    
    // 显示煤场初始状态
    std::cout << "\n2. 煤场初始状态：" << std::endl;
    powerPlant.displayStatus();
    
    // 测试从煤场向筒仓上煤功能
    std::cout << "\n3. 测试从煤场向筒仓上煤功能..." << std::endl;
    
    // 从1号煤场向1号筒仓上烟煤500吨
    powerPlant.supplyCoalFromYardToSilo(0, 0, "烟煤", 500.0);
    
    // 从1号煤场向2号筒仓上无烟煤300吨
    powerPlant.supplyCoalFromYardToSilo(0, 1, "无烟煤", 300.0);
    
    // 从2号煤场向3号筒仓上褐煤400吨
    powerPlant.supplyCoalFromYardToSilo(1, 2, "褐煤", 400.0);
    
    // 从2号煤场向4号筒仓上洗混煤350吨
    powerPlant.supplyCoalFromYardToSilo(1, 3, "洗混煤", 350.0);
    
    // 显示上煤后的煤场和筒仓状态
    std::cout << "\n4. 上煤后煤场和筒仓状态：" << std::endl;
    powerPlant.displayStatus();
    
    // 测试从筒仓向原煤仓上煤功能
    std::cout << "\n5. 测试从筒仓向原煤仓上煤功能..." << std::endl;
    
    // 从1号筒仓向1号锅炉的1号磨煤机上煤100吨
    powerPlant.supplyCoalFromSiloToBunker(0, 0, 0, 100.0);
    
    // 从2号筒仓向1号锅炉的2号磨煤机上煤80吨
    powerPlant.supplyCoalFromSiloToBunker(0, 1, 1, 80.0);
    
    // 从3号筒仓向2号锅炉的3号磨煤机上煤120吨
    powerPlant.supplyCoalFromSiloToBunker(1, 2, 2, 120.0);
    
    // 从4号筒仓向2号锅炉的4号磨煤机上煤90吨
    powerPlant.supplyCoalFromSiloToBunker(1, 3, 3, 90.0);
    
    // 显示最终状态
    std::cout << "\n6. 最终系统状态：" << std::endl;
    powerPlant.displayStatus();
    
    // 测试筒仓煤量不足时自动补充功能
    std::cout << "\n7. 测试筒仓煤量不足时自动补充功能..." << std::endl;
    
    // 假设1号筒仓的烟煤余量不足
    // 先将1号筒仓的煤尽可能多地取出
    std::shared_ptr<Coal> remainingCoal = powerPlant.getSilo(0)->releaseCoal(powerPlant.getSilo(0)->getCurrentAmount() - 10); // 留10吨
    std::cout << "从1号筒仓取出了" << remainingCoal->getQuantity() << "吨煤" << std::endl;
    
    // 再尝试从1号筒仓向1号锅炉的5号磨煤机上煤50吨
    // 应该会自动从煤场补充煤到筒仓
    powerPlant.supplyCoalFromSiloToBunker(0, 0, 4, 50.0);
    
    // 显示最终状态
    std::cout << "\n8. 测试自动补充功能后的系统状态：" << std::endl;
    powerPlant.displayStatus();
    
    std::cout << "\n=== 测试程序结束 ===" << std::endl;
    return 0;
}