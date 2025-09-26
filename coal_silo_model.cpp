#include "coal_silo_model.h"
#include <iostream>
#include <iomanip>
#include <map>
#include <string>
#include <queue>
#include <vector>
#include <memory>
#include <algorithm>  // 用于std::find函数
#include <windows.h>  // 用于设置控制台编码
#include <sstream>    // 用于std::stringstream
#include <random>     // 用于随机数生成

// 定义静态共享资源（保留原有的单例资源，用于系统初始化）
static std::shared_ptr<Silo> g_silos[4];
static std::shared_ptr<CoalYard> g_coalYards[2];

// 初始化静态资源的函数
static bool g_resourcesInitialized = false;

static void initializeSharedResources() {
    if (!g_resourcesInitialized) {
        // 初始化4个筒仓
        for (int i = 0; i < 4; i++) {
            g_silos[i] = std::make_shared<Silo>("筒仓" + std::to_string(i+1), 1500);
        }
        // 初始化2个煤场
        for (int i = 0; i < 2; i++) {
            g_coalYards[i] = std::make_shared<CoalYard>();
        }
        g_resourcesInitialized = true;
    }
}
const double CoalMill::CAPACITY = 30.0;

// 煤类成员函数实现
void Coal::displayInfo() const {
    std::cout << "煤种: " << name << std::endl;
    std::cout << "热值: " << quality.calorificValue << " kJ/kg" << std::endl;
    std::cout << "挥发份: " << quality.volatileMatter << "%" << std::endl;
    std::cout << "硫份: " << quality.sulfurContent << "%" << std::endl;
    std::cout << "灰熔点: " << quality.ashMeltingPoint << "℃" << std::endl;
    std::cout << "数量: " << quantity << " 吨" << std::endl;
}




// 筒仓类成员函数实现
Silo::Silo(std::string name, double capacity = 1500.0) 
    : name(name), capacity(capacity), currentAmount(0), coalSource(SiloCoalSource::YARD1_ONLY),
      yard1Ratio(1.0), yard2Ratio(0.0) {}

// 筒仓类成员函数实现
bool Silo::addCoal(std::shared_ptr<Coal> coal) {
    if (currentAmount + coal->getQuantity() > capacity) {
        std::cout << "筒仓 " << name << " 容量不足，无法添加 " << coal->getName() << std::endl;
        return false;
    }
    
    coalQueue.push(coal);
    currentAmount += coal->getQuantity();
    std::cout << "成功向筒仓 " << name << " 添加 " << coal->getQuantity() 
              << " 吨 " << coal->getName() << std::endl;
    return true;
}

// 设置煤场配煤比例
void Silo::setCoalYardRatio(double yard1Ratio, double yard2Ratio) {
    // 确保比例之和为1.0
    double sum = yard1Ratio + yard2Ratio;
    if (sum > 0) {
        this->yard1Ratio = yard1Ratio / sum;
        this->yard2Ratio = yard2Ratio / sum;
    } else {
        // 默认全部从1号煤场
        this->yard1Ratio = 1.0;
        this->yard2Ratio = 0.0;
    }
    
    std::cout << "筒仓 " << name << " 设置煤场配煤比例: 1号煤场 " << this->yard1Ratio * 100 
              << "%, 2号煤场 " << this->yard2Ratio * 100 << "%" << std::endl;
}

// 从煤场按配置和比例获取煤炭
std::shared_ptr<Coal> Silo::getCoalFromYardsAccordingToConfig(const std::string& coalName, double quantity, std::shared_ptr<CoalYard> yard1, std::shared_ptr<CoalYard> yard2) {
    
    if (!yard1 || !yard2) {
        std::cout << "错误: 无法获取煤场" << std::endl;
        return nullptr;
    }
    
    std::shared_ptr<Coal> resultCoal = nullptr;
    
    switch (coalSource) {
        case SiloCoalSource::YARD1_ONLY: {
            // 仅从1号煤场获取煤炭
            if (yard1->checkCoalAvailability(coalName, quantity)) {
                resultCoal = yard1->releaseCoal(coalName, quantity);
            } else {
                std::cout << "1号煤场没有足够的 " << coalName << " 煤种" << std::endl;
            }
            break;
        }
        
        case SiloCoalSource::YARD2_ONLY: {
            // 仅从2号煤场获取煤炭
            if (yard2->checkCoalAvailability(coalName, quantity)) {
                resultCoal = yard2->releaseCoal(coalName, quantity);
            } else {
                std::cout << "2号煤场没有足够的 " << coalName << " 煤种" << std::endl;
            }
            break;
        }
        
        case SiloCoalSource::BOTH_YARDS: {
            // 从两个煤场按比例获取煤炭
            double quantity1 = quantity * yard1Ratio;
            double quantity2 = quantity * yard2Ratio;
            
            // 检查两个煤场是否都有足够的煤
            bool yard1Available = yard1->checkCoalAvailability(coalName, quantity1);
            bool yard2Available = yard2->checkCoalAvailability(coalName, quantity2);
            
            if (yard1Available && yard2Available) {
                // 从两个煤场获取煤炭
                auto coal1 = yard1->releaseCoal(coalName, quantity1);
                auto coal2 = yard2->releaseCoal(coalName, quantity2);
                
                if (coal1 && coal2) {
                    // 计算混合煤质
                    CoalQuality mixedQuality;
                    mixedQuality.calorificValue = (coal1->getCalorificValue() * yard1Ratio + 
                                                 coal2->getCalorificValue() * yard2Ratio);
                    mixedQuality.volatileMatter = (coal1->getVolatileMatter() * yard1Ratio + 
                                                 coal2->getVolatileMatter() * yard2Ratio);
                    mixedQuality.sulfurContent = (coal1->getSulfurContent() * yard1Ratio + 
                                               coal2->getSulfurContent() * yard2Ratio);
                    mixedQuality.ashMeltingPoint = (coal1->getAshMeltingPoint() * yard1Ratio + 
                                                  coal2->getAshMeltingPoint() * yard2Ratio);
                    
                    // 创建混合煤炭
                    resultCoal = std::make_shared<Coal>(coalName, mixedQuality, quantity);
                    
                    std::cout << "从两个煤场按比例获取煤炭: 1号煤场 " << quantity1 << " 吨, 2号煤场 " 
                              << quantity2 << " 吨" << std::endl;
                }
            } else {
                std::cout << "煤场没有足够的 " << coalName << " 煤种" << std::endl;
                if (!yard1Available) std::cout << "1号煤场煤量不足" << std::endl;
                if (!yard2Available) std::cout << "2号煤场煤量不足" << std::endl;
            }
            break;
        }
    }
    
    return resultCoal;
}

std::shared_ptr<Coal> Silo::releaseCoal(double quantity) {
    if (coalQueue.empty()) {
        std::cout << "筒仓 " << name << " 无煤可出，无法放出 " << std::endl;
        return nullptr;
    }

    std::shared_ptr<Coal> coal = coalQueue.front();
    
    // 如果当前煤种数量足够
    if (coal->getQuantity() >= quantity) {
        // 创建一个新的煤种实例，表示放出的煤
        std::shared_ptr<Coal> releasedCoal = std::make_shared<Coal>(
            coal->getName(),
            coal->getQuality(),
            quantity
        );
        
        // 更新剩余煤量
        coal->setQuantity(coal->getQuantity() - quantity);
        currentAmount -= quantity;
        
        // 如果当前煤种已耗尽，从队列中移除
        if (coal->getQuantity() <= 0) {
            coalQueue.pop();
        }
        
        std::cout << "从筒仓 " << name << " 放出 " << quantity 
                  << " 吨 " << releasedCoal->getName() << std::endl;
        return releasedCoal;
    } else {
        // 当前煤种数量不足，全部放出
        currentAmount -= coal->getQuantity();
        coalQueue.pop();
        return coal;
    }
}

void Silo::displayStatus() const {
    std::cout << "筒仓 " << name << " 状态:" << std::endl;
    std::cout << "容量: " << capacity << " 吨" << std::endl;
    std::cout << "当前存储量: " << currentAmount << " 吨" << std::endl;
    std::cout << "剩余容量: " << capacity - currentAmount << " 吨" << std::endl;
    std::cout << "煤种数量: " << coalQueue.size() << std::endl;
    
    if (!coalQueue.empty()) {
        std::cout << "当前煤种:" << std::endl;
        std::queue<std::shared_ptr<Coal>> tempQueue = coalQueue;
        while (!tempQueue.empty()) {
            std::cout << "- " << tempQueue.front()->getName() << ": " 
                      << tempQueue.front()->getQuantity() << " 吨" << std::endl;
            tempQueue.pop();
        }
    }
}

void Silo::emptySilo() {
    // 创建一个空队列与当前队列交换，实现清空
    std::queue<std::shared_ptr<Coal>> emptyQueue;
    std::swap(coalQueue, emptyQueue);
    // 重置当前存储量
    currentAmount = 0;
    std::cout << "筒仓 " << name << " 已清空所有煤炭" << std::endl;
}

// 煤场类成员函数实现
void CoalYard::addCoalType(std::shared_ptr<Coal> coal) {
    // 遍历煤场中已有的煤种
    for (auto& existingCoal : coalTypes) {
        // 检查名称和所有煤质参数是否相同
        if (existingCoal->getName() == coal->getName() &&
            existingCoal->getCalorificValue() == coal->getCalorificValue() &&
            existingCoal->getVolatileMatter() == coal->getVolatileMatter() &&
            existingCoal->getSulfurContent() == coal->getSulfurContent() &&
            existingCoal->getAshMeltingPoint() == coal->getAshMeltingPoint()) {
            // 找到相同的煤种，累加煤量
            double oldQuantity = existingCoal->getQuantity();
            existingCoal->setQuantity(oldQuantity + coal->getQuantity());
            std::cout << "煤场中已有相同参数的煤种: " << coal->getName() 
                      << "，原数量: " << oldQuantity 
                      << " 吨，新增: " << coal->getQuantity() 
                      << " 吨，总计: " << existingCoal->getQuantity() << " 吨" << std::endl;
            return; // 结束函数，不再添加新煤种
        }
    }
    
    // 如果没有找到相同的煤种，添加新煤种
    coalTypes.push_back(coal);
    std::cout << "煤场添加新煤种: " << coal->getName() << ", 数量: " 
              << coal->getQuantity() << " 吨" << std::endl;
}

bool CoalYard::supplyCoalToSilo(Silo& silo, const std::string& coalName, double quantity) {
    // 使用迭代器而不是基于范围的for循环，以便在需要时可以删除特定元素
    auto it = coalTypes.begin();
    while (it != coalTypes.end()) {
        auto& coal = *it;
        if (coal->getName() == coalName && coal->getQuantity() >= quantity) {
            // 创建一个新的煤种实例，用于添加到筒仓
            std::shared_ptr<Coal> coalForSilo = std::make_shared<Coal>(
                coal->getName(),
                coal->getQuality(),
                quantity
            );
            
            // 向筒仓添加煤
            if (silo.addCoal(coalForSilo)) {
                // 更新煤场中的煤量
                coal->setQuantity(coal->getQuantity() - quantity);
                
                // 如果煤场中的该煤种已耗尽，移除它
                // 由于我们使用的是迭代器，这里可以直接确定要删除的是哪个元素
                // 不需要再次查找，避免误删同名但参数不同的煤种
                if (coal->getQuantity() <= 0) {
                    std::cout << "煤场中的煤种 " << coalName << " 已耗尽，从煤场移除" << std::endl;
                    it = coalTypes.erase(it);
                } else {
                    ++it; // 煤种还有剩余，移动到下一个元素
                }
                return true;
            }
            return false;
        }
        ++it;
    }
    
    std::cout << "煤场中没有足够的 " << coalName << " 或该煤种不存在" << std::endl;
    return false;
}

void CoalYard::displayStatus() const {
    std::cout << "煤场状态:" << std::endl;
    if (coalTypes.empty()) {
        std::cout << "煤场为空" << std::endl;
        return;
    }
    
    for (const auto& coal : coalTypes) {
        std::cout << "- " << coal->getName() << ": " << coal->getQuantity() << " 吨" << std::endl;
    }
}

void CoalYard::emptyCoalYard() {
    coalTypes.clear();
    std::cout << "煤场已清空所有煤炭" << std::endl;
}

std::vector<std::string> CoalYard::getAllCoalNames() const {
    std::vector<std::string> names;
    for (const auto& coal : coalTypes) {
        names.push_back(coal->getName());
    }
    return names;
}

bool CoalYard::checkCoalAvailability(const std::string& coalName, double quantity) const {
        for (const auto& coal : coalTypes) {
            if (coal->getName() == coalName && coal->getQuantity() >= quantity) {
                return true;
            }
        }
        return false;
    }

// 从煤场放出特定煤种的煤
std::shared_ptr<Coal> CoalYard::releaseCoal(const std::string& coalName, double quantity) {
    // 使用迭代器查找并处理特定煤种
    auto it = coalTypes.begin();
    while (it != coalTypes.end()) {
        auto& coal = *it;
        if (coal->getName() == coalName) {
            // 如果请求放出的煤量大于煤场中的煤量，只放出煤场中所有的煤
            double actualQuantity = (quantity > coal->getQuantity()) ? coal->getQuantity() : quantity;
            
            // 创建一个新的煤种实例，表示放出的煤
            std::shared_ptr<Coal> releasedCoal = std::make_shared<Coal>(
                coal->getName(),
                coal->getQuality(),
                actualQuantity
            );
            
            // 更新煤场中的煤量
            coal->setQuantity(coal->getQuantity() - actualQuantity);
            
            // 如果煤场中的该煤种已耗尽，移除它
            if (coal->getQuantity() <= 0) {
                std::cout << "煤场中的煤种 " << coalName << " 已耗尽，从煤场移除" << std::endl;
                it = coalTypes.erase(it);
            } else {
                ++it; // 煤种还有剩余，移动到下一个元素
            }
            
            std::cout << "从煤场放出 " << actualQuantity << " 吨 " << coalName << std::endl;
            return releasedCoal;
        }
        ++it;
    }
    
    std::cout << "煤场中没有找到煤种 " << coalName << "" << std::endl;
    return nullptr;
}

// 原煤仓类成员函数实现
RawCoalBunker::RawCoalBunker(std::string name, double capacity) 
    : name(name), capacity(capacity), currentAmount(0) {}

bool RawCoalBunker::receiveCoal(std::shared_ptr<Coal> coal) {
    if (coal == nullptr) {
        std::cout << "没有接收到煤" << std::endl;
        return false;
    }
    
    if (currentAmount + coal->getQuantity() > capacity) {
        std::cout << "原煤仓 " << name << " 容量不足，无法接收 " 
                  << coal->getQuantity() << " 吨 " << coal->getName() << std::endl;
        return false;
    }
    
    receivedCoal.push_back(coal);
    currentAmount += coal->getQuantity();
    std::cout << "原煤仓 " << name << " 成功接收 " << coal->getQuantity() 
              << " 吨 " << coal->getName() << std::endl;
    return true;
}

std::shared_ptr<Coal> RawCoalBunker::releaseCoal(double quantity) {
    if (receivedCoal.empty() || currentAmount < quantity) {
        std::cout << "原煤仓 " << name << " 煤炭不足，无法放出 " << quantity << " 吨" << std::endl;
        return nullptr;
    }

    // 实现先进先出(FIFO)取煤策略
    std::shared_ptr<Coal> coal = receivedCoal.front();
    
    if (coal->getQuantity() >= quantity) {
        // 创建一个新的煤种实例，表示放出的煤
        std::shared_ptr<Coal> releasedCoal = std::make_shared<Coal>(
            coal->getName(),
            coal->getQuality(),
            quantity
        );
        
        // 更新剩余煤量
        coal->setQuantity(coal->getQuantity() - quantity);
        currentAmount -= quantity;
        
        // 如果当前煤种已耗尽，从列表中移除
        if (coal->getQuantity() <= 0) {
            receivedCoal.erase(receivedCoal.begin());
        }
        
        return releasedCoal;
    } else {
        // 煤量不足，返回所有剩余煤
        currentAmount -= coal->getQuantity();
        receivedCoal.erase(receivedCoal.begin()); // 修复：使用erase而不是pop_back
        return coal;
    }
}

void RawCoalBunker::displayStatus() const {
    std::cout << "原煤仓 " << name << " 状态:" << std::endl;
    std::cout << "容量: " << capacity << " 吨" << std::endl;
    std::cout << "当前存储量: " << currentAmount << " 吨" << std::endl;
    std::cout << "剩余容量: " << capacity - currentAmount << " 吨" << std::endl;
    
    if (!receivedCoal.empty()) {
        std::cout << "煤种明细:" << std::endl;
        for (const auto& coal : receivedCoal) {
            std::cout << "- " << coal->getName() << ": " << coal->getQuantity() << " 吨" << std::endl;
        }
    }
}

void RawCoalBunker::emptyBunker() {
    receivedCoal.clear();
    currentAmount = 0;
    std::cout << "原煤仓 " << name << " 已清空所有煤炭" << std::endl;
    }


// 磨煤机类成员函数实现
CoalMill::CoalMill(std::string name, double bunkerCapacity) 
    : name(name), coalAmount(0) {
    std::string millName = name + "-磨煤机";
    // 创建磨煤机自己的原煤仓
    correspondingBunker = std::make_shared<RawCoalBunker>(name + "_原煤仓", bunkerCapacity);
}

void CoalMill::updateMillStatus(double newCoalAmount, const std::vector<std::pair<std::shared_ptr<Coal>, double>>& newProportions) {
    coalAmount = newCoalAmount;
    coalTypeProportions = newProportions;
}

bool CoalMill::takeCoalFromBunker(double quantity) {
    if (coalAmount + quantity > CAPACITY) {
        std::cout << "磨煤机 " << name << " 容量不足，无法添加 " << quantity << " 吨煤" << std::endl;
        return false;
    }
    
    // 从对应原煤仓取煤
    std::shared_ptr<Coal> coal = correspondingBunker->releaseCoal(quantity);
    
    if (coal) {
        // 确保煤量不为零
        if (coal->getQuantity() <= 0) {
            std::cout << "警告：磨煤机 " << name << " 从 " << correspondingBunker->getName() 
                      << " 取煤成功，但煤量为零" << std::endl;
            return false;
        }
        
        coalAmount += coal->getQuantity();
        updateCoalTypeQuantity(coal);
        std::cout << "磨煤机 " << name << " 从 " << correspondingBunker->getName() 
                  << " 成功取煤 " << coal->getQuantity() << " 吨" << std::endl;
        return true;
    }
    
    std::cout << "磨煤机 " << name << " 从 " << correspondingBunker->getName() 
              << " 取煤失败，无法获取煤" << std::endl;
    return false;
}

void CoalMill::updateCoalTypeQuantity(std::shared_ptr<Coal> newCoal) {
    std::string coalName = newCoal->getName();
    double coalQuantity = newCoal->getQuantity();
    
    // 查找是否已有该煤种
    for (auto& pair : coalTypeProportions) {
        if (pair.first->getName() == coalName) {
            // 更新煤量
            pair.second += coalQuantity;
            return;
        }
    }
    
    // 如果是新煤种，添加到列表
    // 创建新煤种对象，仅复制参数，不共享数量
    std::shared_ptr<Coal> coalCopy = std::make_shared<Coal>(
        newCoal->getName(),
        newCoal->getQuality(),
        coalQuantity
    );
    coalTypeProportions.push_back({coalCopy, coalQuantity});
}

std::shared_ptr<CoalMill> CoalMill::predictMillFinalStatus(double hourlyConsumption) {
    // 参数: hourlyConsumption - 0.25小时消耗的燃煤量
    // 返回: 磨煤机最终状态的shared_ptr

    // 检查参数有效性
    if (hourlyConsumption <= 0) {
        std::cout << "耗煤量必须大于0" << std::endl;
        return nullptr;
    }
    
    // 复制当前状态用于预测
    // 当前磨煤机内的煤量 (吨)
    double currentMillCoal = coalAmount;
    std::vector<std::pair<std::shared_ptr<Coal>, double>> currentProportions = coalTypeProportions;
    
    // 模拟0.25小时的变化（一个时间步）
    // 消耗煤炭
    double consumption = hourlyConsumption;
    if (currentMillCoal < consumption) {
        consumption = currentMillCoal;
    }
    
    currentMillCoal -= consumption;
    
    // 更新煤种数量（按比例消耗）
    double initialTotalCoal = 0;
    for (const auto& pair : currentProportions) {
        initialTotalCoal += pair.second;
    }
    
    if (initialTotalCoal > 0 && currentMillCoal > 0) {
        double reductionRatio = (initialTotalCoal - consumption) / initialTotalCoal;
        for (auto& pair : currentProportions) {
            pair.second *= reductionRatio;
        }
    } else if (currentMillCoal == 0) {
        currentProportions.clear();
    }
    
    // 如果磨煤机内煤量不足，从原煤仓补充到运行容量（30吨）
    // 注意：这里是在消耗了一定量的煤（最多13吨/0.25小时）后补充到运行容量
    double remainingCoalInBunker = correspondingBunker->getCurrentAmount();
    if (currentMillCoal < CoalMill::CAPACITY && remainingCoalInBunker > 0) {
        // 当磨煤机未达到最大煤量且原煤仓还有煤时继续取煤
        while (currentMillCoal < CoalMill::CAPACITY && remainingCoalInBunker > 0) {
            double needed = CoalMill::CAPACITY - currentMillCoal;
            double take = std::min(needed, remainingCoalInBunker);
            
            // 通过releaseCoal方法取煤，确保遵循FIFO策略
            std::shared_ptr<Coal> newCoal = correspondingBunker->releaseCoal(take);
            
            if (newCoal == nullptr) {
                // 如果取煤失败（原煤仓为空或煤量不足）
                std::cout << "警告: 原煤仓 " << correspondingBunker->getName() << " 无法取出 " << take << " 吨煤!" << std::endl;
                remainingCoalInBunker = 0; // 更新原煤仓状态为空
                break; // 退出循环
            } else {
                // 更新取煤量为实际取出的煤量
                take = newCoal->getQuantity();
                
                // 实际从原煤仓取煤
                remainingCoalInBunker -= take;
                currentMillCoal += take;
                
                // 更新煤种煤量
                bool found = false;
                for (auto& pair : currentProportions) {
                    if (pair.first->getName() == newCoal->getName()) {
                        pair.second += take;
                        found = true;
                        break;
                    }
                }
                
                if (!found) {
                    // 创建新煤种对象
                    std::shared_ptr<Coal> coalCopy = std::make_shared<Coal>(
                        newCoal->getName(),
                        newCoal->getQuality(),
                        take
                    );
                    currentProportions.push_back({coalCopy, take});
                }
            }
        }
    }
    
    // 创建预测后的磨煤机状态
    std::shared_ptr<CoalMill> predictedMill = std::make_shared<CoalMill>(*this);
    // 更新预测后的磨煤机状态
    predictedMill->coalAmount = currentMillCoal;
    predictedMill->coalTypeProportions = currentProportions;
    
    return predictedMill;
}

void CoalMill::displayStatus() const {
    std::cout << "磨煤机 " << name << " 状态:" << std::endl;
    std::cout << "当前存煤量: " << coalAmount << " 吨" << std::endl;
    std::cout << "运行容量: " << CoalMill::CAPACITY << " 吨" << std::endl;
    std::cout << "对应原煤仓: " << correspondingBunker->getName() << std::endl;
    
    if (!coalTypeProportions.empty()) {
        std::cout << "煤种及煤量:" << std::endl;
        for (const auto& pair : coalTypeProportions) {
            std::cout << "- " << pair.first->getName() << ": " << pair.second << " 吨" << std::endl;
            std::cout << "  热值: " << pair.first->getCalorificValue() << " kJ/kg" << std::endl;
            std::cout << "  挥发份: " << pair.first->getVolatileMatter() << "%" << std::endl;
            std::cout << "  硫份: " << pair.first->getSulfurContent() << "%" << std::endl;
            std::cout << "  灰熔点: " << pair.first->getAshMeltingPoint() << "℃" << std::endl;
        }
    }
}

CoalQuality CoalMill::getOutletCoalQuality() const {
    // 检查磨煤机内是否有煤
    if (coalTypeProportions.empty() || coalAmount == 0) {
        return CoalQuality(); // 返回默认值
    }
    
    // 计算加权平均煤质参数
    double totalCalorificValue = 0.0;
    double totalVolatileMatter = 0.0;
    double totalSulfurContent = 0.0;
    double totalAshMeltingPoint = 0.0;
    
    // 按煤量加权计算
    for (const auto& pair : coalTypeProportions) {
        double proportion = pair.second / coalAmount; // 煤种占比
        totalCalorificValue += pair.first->getCalorificValue() * proportion;
        totalVolatileMatter += pair.first->getVolatileMatter() * proportion;
        totalSulfurContent += pair.first->getSulfurContent() * proportion;
        totalAshMeltingPoint += pair.first->getAshMeltingPoint() * proportion;
    }
    
    // 返回加权平均煤质
    return CoalQuality(totalCalorificValue, totalVolatileMatter, totalSulfurContent, totalAshMeltingPoint);
}

void CoalMill::displayOutletCoalQuality() const {
    std::cout << "磨煤机 " << name << " 出口煤质情况:" << std::endl;
    
    if (coalTypeProportions.empty() || coalAmount == 0) {
        std::cout << "磨煤机内无煤，无法计算出口煤质" << std::endl;
        return;
    }
    
    // 获取加权平均煤质
    CoalQuality quality = getOutletCoalQuality();
    
    // 输出加权平均煤质参数
    std::cout << "加权平均煤质参数：" << std::endl;
    std::cout << "- 热值: " << std::fixed << std::setprecision(2) << quality.calorificValue << " kJ/kg" << std::endl;
    std::cout << "- 挥发份: " << std::fixed << std::setprecision(2) << quality.volatileMatter << "%" << std::endl;
    std::cout << "- 硫份: " << std::fixed << std::setprecision(2) << quality.sulfurContent << "%" << std::endl;
    std::cout << "- 灰熔点: " << std::fixed << std::setprecision(2) << quality.ashMeltingPoint << "℃" << std::endl;
    
    // 输出各煤种占比信息
    std::cout << "各煤种占比：" << std::endl;
    for (const auto& pair : coalTypeProportions) {
        double proportionPercent = (pair.second / coalAmount) * 100;
        std::cout << "- " << pair.first->getName() << ": " << std::fixed << std::setprecision(2) 
                  << proportionPercent << "% (" << pair.second << " 吨)" << std::endl;
    }
}


// 锅炉类实现
Boiler::Boiler(std::string name, double bunkerCapacity) : name(name), NUM_MILLS(6), lastLoad(-1.0) {
    // 创建6台磨煤机，分别为A-F
    std::string letters[] = {"A", "B", "C", "D", "E", "F"};
    for (int i = 0; i < NUM_MILLS; i++) {
        std::string millName = name + "-磨煤机" + letters[i];
        coalMills.push_back(std::make_shared<CoalMill>(millName, bunkerCapacity));
        
        // 默认配置：所有原煤仓从所有筒仓获取煤
        bunkerCoalSourceConfig[i] = BunkerCoalSource::ALL_SILOS;
    }
    std::cout << "锅炉 " << name << " 创建完成，包含6台磨煤机(A-F)" << std::endl;
}

// 复制构造函数实现
Boiler::Boiler(const Boiler& other) : name(other.name), lastLoad(other.lastLoad), 
    bunkerCoalSourceConfig(other.bunkerCoalSourceConfig),
    bunkerSpecificSilosConfig(other.bunkerSpecificSilosConfig),
    bunkerSiloRatioConfig(other.bunkerSiloRatioConfig) {
    // 注意：不再深拷贝筒仓和煤场资源，这些资源现在由PowerPlant类管理
    
    // 深拷贝磨煤机和原煤仓
    for (int i = 0; i < NUM_MILLS; ++i) {
        auto originalMill = other.coalMills[i];
        // 创建新的磨煤机实例
        auto newMill = std::make_shared<CoalMill>(originalMill->getName(), originalMill->getCorrespondingBunker()->getCapacity());
        
        // 复制磨煤机状态
        newMill->updateMillStatus(originalMill->getCoalAmount(), originalMill->getCoalTypeProportions());
        
        // 复制原煤仓中的煤
        auto originalBunker = originalMill->getCorrespondingBunker();
        auto newBunker = newMill->getCorrespondingBunker();
        
        // 深拷贝原煤仓中的所有煤
        const auto& originalCoals = originalBunker->getCoalTypes();
        for (const auto& originalCoal : originalCoals) {
            // 创建煤的副本
            auto coalCopy = std::make_shared<Coal>(originalCoal->getName(), originalCoal->getQuality(), originalCoal->getQuantity());
            // 将副本添加到新的原煤仓
            newBunker->receiveCoal(coalCopy);
        }
        
        coalMills.push_back(newMill);
    }
    
    std::cout << "锅炉 " << name << " 复制完成，磨煤机和原煤仓资源已深拷贝" << std::endl;
}

// 向指定磨煤机对应的原煤仓添加煤
bool Boiler::addCoalToMillBunker(int millIndex, std::shared_ptr<Coal> coal) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return false;
    }
    return coalMills[millIndex]->getCorrespondingBunker()->receiveCoal(coal);
}

// 从指定筒仓向指定磨煤机供煤
bool Boiler::addCoalToMillBunkerFromSilo(int millIndex, std::shared_ptr<Silo> silo, double quantity) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return false;
    }
    
    if (!silo) {
        std::cout << "无效的筒仓指针" << std::endl;
        return false;
    }
    
    // 检查磨煤机和对应的原煤仓
    if (millIndex < 0 || millIndex >= coalMills.size()) {
        std::cout << "磨煤机索引超出范围: " << millIndex << std::endl;
        return false;
    }
    
    auto mill = coalMills[millIndex];
    auto bunker = mill->getCorrespondingBunker();
    if (!bunker) {
        std::cout << "磨煤机" << millIndex << "没有对应的原煤仓" << std::endl;
        return false;
    }
    
    // 检查原煤仓剩余容量
    double remainingCapacity = bunker->getCapacity() - bunker->getCurrentAmount();
    if (remainingCapacity <= 0) {
        std::cout << "磨煤机" << millIndex << "的原煤仓已满，无法再接收煤" << std::endl;
        return false;
    }
    
    // 计算实际可接收的煤量，不超过原煤仓剩余容量
    double actualCoalToAdd = std::min(quantity, remainingCapacity);
    
    // 从筒仓中获取煤
    std::shared_ptr<Coal> coal = silo->releaseCoal(actualCoalToAdd);
    if (!coal) {
        std::cout << "筒仓" << silo->getName() << "中没有足够的煤，尝试获取" << actualCoalToAdd << "吨" << std::endl;
        return false;
    }
    
    // 将煤添加到磨煤机对应的原煤仓
    bool result = bunker->receiveCoal(coal);
    if (!result) {
        std::cout << "将煤添加到磨煤机" << millIndex << "的原煤仓失败" << std::endl;
    }
    
    return result;
}




// 注：这里的getCoalYard和getSilo方法已在文件开头定义，此处注释掉避免重复定义
/*
// 获取共享的煤场
std::shared_ptr<CoalYard> Boiler::getCoalYard(int yardIndex) {
    initializeSharedResources();
    if (yardIndex < 1 || yardIndex > 2) {
        std::cout << "煤场索引无效，应在1-2之间" << std::endl;
        return nullptr;
    }
    return sharedCoalYards[yardIndex - 1];
}

// 获取共享的筒仓
std::shared_ptr<Silo> Boiler::getSilo(int siloIndex) {
    initializeSharedResources();
    if (siloIndex < 1 || siloIndex > 4) {
        std::cout << "筒仓索引无效，应在1-4之间" << std::endl;
        return nullptr;
    }
    return sharedSilos[siloIndex - 1];
}
*/

// 实现Boiler类的getSilo方法（使用全局静态资源）
std::shared_ptr<Silo> Boiler::getSilo(int siloIndex) {
    initializeSharedResources();
    if (siloIndex < 1 || siloIndex > 4) {
        std::cout << "筒仓索引无效，应在1-4之间" << std::endl;
        return nullptr;
    }
    return g_silos[siloIndex - 1];
}

// 检查共享资源是否已初始化
bool Boiler::areResourcesInitialized() {
    return g_resourcesInitialized;
}

// 初始化共享资源
void Boiler::initializeSharedResources() {
    ::initializeSharedResources();
}

// 设置原煤仓上煤来源配置（指定单个筒仓）
void Boiler::setBunkerCoalSourceToSpecificSilo(int millIndex, int siloIndex) {
    if (millIndex < 0 || millIndex >= NUM_MILLS || siloIndex < 1 || siloIndex > 4) {
        std::cout << "磨煤机索引或筒仓索引无效" << std::endl;
        return;
    }
    
    bunkerCoalSourceConfig[millIndex] = BunkerCoalSource::SPECIFIC_SILO;
    bunkerSpecificSilosConfig[millIndex] = {siloIndex};
    std::cout << "锅炉" << name << "-磨煤机" << millIndex << "的原煤仓上煤来源已设置为特定筒仓：" << siloIndex << std::endl;
}

// 设置原煤仓上煤来源配置（指定多个筒仓）
void Boiler::setBunkerCoalSourceToMultipleSilos(int millIndex, const std::vector<int>& siloIndices) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return;
    }
    
    // 验证筒仓索引是否有效
    for (int index : siloIndices) {
        if (index < 1 || index > 4) {
            std::cout << "筒仓索引无效：" << index << std::endl;
            return;
        }
    }
    
    bunkerCoalSourceConfig[millIndex] = BunkerCoalSource::MULTIPLE_SILOS;
    bunkerSpecificSilosConfig[millIndex] = siloIndices;
    std::cout << "锅炉" << name << "-磨煤机" << millIndex << "的原煤仓上煤来源已设置为多个筒仓" << std::endl;
}

// 设置原煤仓上煤来源配置（所有筒仓）
void Boiler::setBunkerCoalSourceToAllSilos(int millIndex) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return;
    }
    
    bunkerCoalSourceConfig[millIndex] = BunkerCoalSource::ALL_SILOS;
    bunkerSpecificSilosConfig[millIndex].clear(); // 不需要具体筒仓列表
    
    // 设置默认的均等配煤比例
    std::map<int, double> equalRatios;
    for (int i = 1; i <= 4; ++i) {
        equalRatios[i] = 0.25; // 4个筒仓均分
    }
    setBunkerSiloRatio(millIndex, equalRatios);
    
    std::cout << "锅炉" << name << "-磨煤机" << millIndex << "的原煤仓上煤来源已设置为所有筒仓，配煤比例均等" << std::endl;
}

// 获取原煤仓上煤来源配置
BunkerCoalSource Boiler::getBunkerCoalSource(int millIndex) const {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return BunkerCoalSource::ALL_SILOS; // 默认返回所有筒仓
    }
    
    auto it = bunkerCoalSourceConfig.find(millIndex);
    if (it != bunkerCoalSourceConfig.end()) {
        return it->second;
    }
    
    return BunkerCoalSource::ALL_SILOS; // 默认返回所有筒仓
}

// 获取指定原煤仓对应的具体筒仓列表
std::vector<int> Boiler::getBunkerSpecificSilos(int millIndex) const {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return {};
    }
    
    auto it = bunkerSpecificSilosConfig.find(millIndex);
    if (it != bunkerSpecificSilosConfig.end()) {
        return it->second;
    }
    
    return {};
}

// 设置原煤仓从多个筒仓的配煤比例
void Boiler::setBunkerSiloRatio(int millIndex, const std::map<int, double>& siloRatios) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return;
    }
    
    // 验证筒仓索引是否有效
    double totalRatio = 0.0;
    for (const auto& pair : siloRatios) {
        int siloIndex = pair.first;
        double ratio = pair.second;
        
        if (siloIndex < 1 || siloIndex > 4) {
            std::cout << "筒仓索引无效：" << siloIndex << std::endl;
            return;
        }
        
        if (ratio < 0.0) {
            std::cout << "配煤比例不能为负数：" << ratio << std::endl;
            return;
        }
        
        totalRatio += ratio;
    }
    
    if (totalRatio <= 0.0) {
        std::cout << "配煤比例总和必须大于0" << std::endl;
        return;
    }
    
    // 归一化比例，确保总和为1.0
    std::map<int, double> normalizedRatios;
    for (const auto& pair : siloRatios) {
        normalizedRatios[pair.first] = pair.second / totalRatio;
    }
    
    // 保存配煤比例配置
    bunkerSiloRatioConfig[millIndex] = normalizedRatios;
    
    std::cout << "锅炉" << name << "-磨煤机" << millIndex << "的原煤仓配煤比例已设置：" << std::endl;
    for (const auto& pair : normalizedRatios) {
        std::cout << "  筒仓" << pair.first << ": " << pair.second * 100 << "%" << std::endl;
    }
}

// 获取原煤仓从多个筒仓的配煤比例
std::map<int, double> Boiler::getBunkerSiloRatio(int millIndex) const {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return {};
    }
    
    auto it = bunkerSiloRatioConfig.find(millIndex);
    if (it != bunkerSiloRatioConfig.end()) {
        return it->second;
    }
    
    return {};
}

// 从多个筒仓按比例获取煤炭并混合
std::shared_ptr<Coal> Boiler::getCoalFromMultipleSilosWithRatio(int millIndex, const std::string& coalName, double quantity) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return nullptr;
    }
    
    // 获取配置的筒仓和比例
    std::vector<int> siloIndices;
    std::map<int, double> siloRatios;
    
    BunkerCoalSource sourceType = getBunkerCoalSource(millIndex);
    
    switch (sourceType) {
        case BunkerCoalSource::SPECIFIC_SILO: {
            // 单个筒仓，比例为1.0
            siloIndices = getBunkerSpecificSilos(millIndex);
            if (siloIndices.empty()) {
                std::cout << "未配置具体筒仓" << std::endl;
                return nullptr;
            }
            siloRatios[siloIndices[0]] = 1.0;
            break;
        }
        
        case BunkerCoalSource::MULTIPLE_SILOS: {
            // 多个筒仓，使用配置的比例
            siloIndices = getBunkerSpecificSilos(millIndex);
            siloRatios = getBunkerSiloRatio(millIndex);
            
            // 如果没有配置比例，则均分
            if (siloRatios.empty() && !siloIndices.empty()) {
                double equalRatio = 1.0 / siloIndices.size();
                for (int index : siloIndices) {
                    siloRatios[index] = equalRatio;
                }
            }
            break;
        }
        
        case BunkerCoalSource::ALL_SILOS: {
            // 所有筒仓，使用配置的比例
            siloRatios = getBunkerSiloRatio(millIndex);
            
            // 如果没有配置比例，则均分
            if (siloRatios.empty()) {
                for (int i = 1; i <= 4; ++i) {
                    siloRatios[i] = 0.25;
                }
            }
            
            // 获取所有筒仓索引
            for (const auto& pair : siloRatios) {
                siloIndices.push_back(pair.first);
            }
            break;
        }
    }
    
    if (siloIndices.empty() || siloRatios.empty()) {
        std::cout << "未配置有效的筒仓或比例" << std::endl;
        return nullptr;
    }
    
    // 检查所有筒仓是否都有足够的煤
    std::vector<std::pair<int, double>> validSilos; // <筒仓索引, 需要的煤量>
    double totalRatio = 0.0;
    
    for (int siloIndex : siloIndices) {
        // 使用Boiler::getSilo方法获取筒仓
        auto silo = getSilo(siloIndex);
        if (!silo) {
            std::cout << "无法获取筒仓" << siloIndex << std::endl;
            continue;
        }
        
        double ratio = siloRatios[siloIndex];
        double requiredQuantity = quantity * ratio;
        
        // 检查筒仓是否有足够的煤
        if (silo->getCurrentAmount() >= requiredQuantity) {
            validSilos.push_back({siloIndex, requiredQuantity});
            totalRatio += ratio;
        } else {
            std::cout << "筒仓" << siloIndex << "没有足够的煤量，需要" << requiredQuantity 
                      << "吨，但只有" << silo->getCurrentAmount() << "吨" << std::endl;
        }
    }
    
    if (validSilos.empty()) {
        std::cout << "没有筒仓有足够的煤量" << std::endl;
        return nullptr;
    }
    
    // 如果只有部分筒仓有足够的煤，重新归一化比例
    if (totalRatio < 1.0) {
        for (auto& pair : validSilos) {
            pair.second = quantity * (siloRatios[pair.first] / totalRatio);
        }
    }
    
    // 从各个筒仓获取煤炭并混合
    std::vector<std::shared_ptr<Coal>> coalParts;
    double actualTotalQuantity = 0.0;
    
    for (const auto& pair : validSilos) {
        int siloIndex = pair.first;
        double requiredQuantity = pair.second;
        
        // 使用Boiler::getSilo方法获取筒仓
        auto silo = getSilo(siloIndex);
        if (!silo) {
            continue;
        }
        
        auto coal = silo->releaseCoal(requiredQuantity);
        
        if (coal) {
            coalParts.push_back(coal);
            actualTotalQuantity += coal->getQuantity();
        }
    }
    
    if (coalParts.empty()) {
        std::cout << "未能从任何筒仓获取煤炭" << std::endl;
        return nullptr;
    }
    
    // 计算混合煤质（加权平均）
    CoalQuality mixedQuality;
    mixedQuality.calorificValue = 0.0;
    mixedQuality.volatileMatter = 0.0;
    mixedQuality.sulfurContent = 0.0;
    mixedQuality.ashMeltingPoint = 0.0;
    
    for (const auto& coal : coalParts) {
        double weight = coal->getQuantity() / actualTotalQuantity;
        mixedQuality.calorificValue += coal->getCalorificValue() * weight;
        mixedQuality.volatileMatter += coal->getVolatileMatter() * weight;
        mixedQuality.sulfurContent += coal->getSulfurContent() * weight;
        mixedQuality.ashMeltingPoint += coal->getAshMeltingPoint() * weight;
    }
    
    // 创建混合煤炭
    auto mixedCoal = std::make_shared<Coal>(coalName, mixedQuality, actualTotalQuantity);
    
    std::cout << "从多个筒仓按比例获取煤炭并混合，总量：" << actualTotalQuantity << "吨" << std::endl;
    std::cout << "混合煤质：热值" << mixedQuality.calorificValue 
              << "kJ/kg，挥发份" << mixedQuality.volatileMatter 
              << "%，硫份" << mixedQuality.sulfurContent 
              << "%，灰熔点" << mixedQuality.ashMeltingPoint << "℃" << std::endl;
    
    return mixedCoal;
}

// 为指定磨煤机获取煤炭
std::shared_ptr<Coal> Boiler::getCoalForMill(int millIndex, const std::string& coalName, double quantity) {
    if (millIndex < 0 || millIndex >= NUM_MILLS) {
        std::cout << "磨煤机索引无效" << std::endl;
        return nullptr;
    }
    
    // 使用混合配煤机制从多个筒仓按比例获取煤炭
    return getCoalFromMultipleSilosWithRatio(millIndex, coalName, quantity);
}

// 显示锅炉状态
void Boiler::displayStatus() const {
    std::cout << "锅炉 " << name << " 状态:" << std::endl;
    for (const auto& mill : coalMills) {
        std::cout << "磨煤机名称: " << mill->getName() << std::endl;
        std::cout << "当前存煤量: " << mill->getCoalAmount() << " 吨" << std::endl;
        std::cout << "对应的原煤仓状态: " << std::endl;
        mill->getCorrespondingBunker()->displayStatus();
        std::cout << "------------------------" << std::endl;
    }
}

// 获取磨煤机
std::shared_ptr<CoalMill> Boiler::getMill(int index) {
    if (index >= 0 && index < NUM_MILLS) {
        return coalMills[index];
    }
    return nullptr;
}

// 根据未来负荷预测值预测各磨煤机每0.25小时燃煤量及煤质变化情况
// 创建一个预测专用的方法，使用锅炉的副本而不是修改原锅炉
std::vector<BoilerPredictionResult> Boiler::predictMillConsumptionByLoad(const std::vector<double>& futureLoads) {
    // 创建一个当前锅炉的副本用于预测，避免修改原始状态
    std::shared_ptr<Boiler> predictionBoiler = std::make_shared<Boiler>(*this);
    
    // 使用副本进行预测
    return predictionBoiler->actualPredictMillConsumptionByLoad(futureLoads);
}

// 实际的预测方法，会修改调用它的锅炉实例的状态
std::vector<BoilerPredictionResult> Boiler::actualPredictMillConsumptionByLoad(const std::vector<double>& futureLoads) {
    std::vector<BoilerPredictionResult> results;
    
    // 磨煤机优先级顺序: B、E → D、F → A、C
    // 索引对应关系: A(0), B(1), C(2), D(3), E(4), F(5)
    std::vector<int> priorityOrder = {1, 4, 3, 5, 0, 2};
    
    // 发电煤耗标准: 290g/kWh标准煤
    const double STANDARD_COAL_CONSUMPTION = 0.29; // kg/kWh
    const double STANDARD_COAL_CALORIFIC_VALUE = 29307; // kJ/kg (标准煤热值)
    const double NORMAL_OPERATING_COAL_AMOUNT = 30.0; // 正常运行煤量30吨
    
    // 对每个负荷预测值进行处理
    for (size_t i = 0; i < futureLoads.size(); ++i) {
        BoilerPredictionResult result("t" + std::to_string(i+1), futureLoads[i]);
        
        // 检查负荷范围
        double loadMW = std::max(120.0, std::min(650.0, futureLoads[i]));
        
        // 1. 根据负荷计算发电量、标准煤量和燃煤发热量
        double energyMWh = loadMW * 0.25; // 计算0.25小时发电量 (MWh)
        double standardCoalNeeded = energyMWh * STANDARD_COAL_CONSUMPTION; // 计算所需标准煤量 (吨)
        
        // 计算总实际煤量需求
        double totalActualCoal = 0;
        
        // 计算所有磨煤机中煤的平均热值（无论是否运行）
        double totalHeatValue = 0;
        int millsWithCoal = 0;
        for (const auto& mill : coalMills) {
            if (mill->getCoalAmount() > 0) {
                CoalQuality quality = mill->getOutletCoalQuality();
                if (quality.calorificValue > 0) {
                    totalHeatValue += quality.calorificValue;
                    millsWithCoal++;
                }
            }
        }
        
        // 如果没有煤的磨煤机，使用标准煤热值
        double avgHeatValue = (millsWithCoal > 0) ? (totalHeatValue / millsWithCoal) : STANDARD_COAL_CALORIFIC_VALUE;
        
        // 计算实际需要的煤量
        totalActualCoal = standardCoalNeeded * (STANDARD_COAL_CALORIFIC_VALUE / avgHeatValue);
        
        // 2. 检查各磨煤机煤量，不足则补煤至正常运行煤量
        for (int millIndex : priorityOrder) {
            auto mill = coalMills[millIndex];
            double currentCoal = mill->getCoalAmount();
            
            if (currentCoal < NORMAL_OPERATING_COAL_AMOUNT) {
                double neededCoal = NORMAL_OPERATING_COAL_AMOUNT - currentCoal;
                
                // 尝试从原煤仓补煤
                mill->takeCoalFromBunker(neededCoal);
                if (mill->getCoalAmount() >= NORMAL_OPERATING_COAL_AMOUNT) {
                    std::cout << "磨煤机 " << mill->getName() << " 已补煤至正常运行煤量，当前煤量: " 
                              << mill->getCoalAmount() << " 吨" << std::endl;
                } else {
                    std::cout << "警告: 磨煤机 " << mill->getName() 
                              << " 无法完全补煤至正常运行煤量，当前煤量: " << mill->getCoalAmount() << " 吨" << std::endl;
                }
            }
        }
        
        // 重新计算补煤后的平均热值
        totalHeatValue = 0;
        millsWithCoal = 0;
        for (const auto& mill : coalMills) {
            if (mill->getCoalAmount() > 0) {
                CoalQuality quality = mill->getOutletCoalQuality();
                    if (quality.calorificValue > 0) {
                        totalHeatValue += quality.calorificValue;
                        millsWithCoal++;
                    }
                }
            }
            
            avgHeatValue = (millsWithCoal > 0) ? (totalHeatValue / millsWithCoal) : STANDARD_COAL_CALORIFIC_VALUE;
            totalActualCoal = standardCoalNeeded * (STANDARD_COAL_CALORIFIC_VALUE / avgHeatValue);
            
            // 确保有足够的煤量启动至少一台磨煤机
            if (totalActualCoal < 6.0 && loadMW > 120.0) {
                totalActualCoal = 6.0; // 至少需要6吨煤（24吨/小时的四分之一）启动一台磨煤机
            }
            
            // 添加调试输出
            std::cout << "\n调试信息：" << std::endl;
            std::cout << "时间间隔: " << result.timeInterval << ", 负荷: " << loadMW << " MW" << std::endl;
            std::cout << "发电量: " << energyMWh << " MWh" << std::endl;
            std::cout << "需要标准煤量: " << standardCoalNeeded << " 吨" << std::endl;
            std::cout << "磨煤机内平均热值: " << avgHeatValue << " kJ/kg" << std::endl;
            std::cout << "实际需要的煤量: " << totalActualCoal << " 吨" << std::endl;
            
            // 显示各磨煤机的煤量
            for (int i = 0; i < NUM_MILLS; ++i) {
                auto mill = coalMills[i];
                std::cout << "磨煤机 " << mill->getName() << " 煤量: " << mill->getCoalAmount() << " 吨" << std::endl;
            }
            
            // 3. 按优先级顺序确定启动磨煤机数量
            std::vector<int> activeMills; // 已启动的磨煤机索引
            
            // 检查是否是负荷下降情况
            bool isLoadDecreasing = (lastLoad > 0 && loadMW < lastLoad);
            
            // 更新lastLoad为当前负荷
            lastLoad = loadMW;
            
            // 先尝试只启动B、E磨煤机（无论负荷是否下降，启动顺序不变）
            std::vector<int> initialMills = {1, 4}; // B、E磨煤机
            bool hasEnoughHeat = false;
            
            // 计算B、E磨煤机可提供的总热量，考虑每台磨煤机0.25小时最多13吨的消耗限制
            double totalPossibleHeatFromBE = 0;
            const double MAX_COAL_PER_MILL = 13.0; // 每台磨煤机0.25小时最多消耗13吨煤
            for (int millIndex : initialMills) {
                auto mill = coalMills[millIndex];
                if (mill->getCoalAmount() >= 6.0) { // 至少需要6吨煤才能运行
                    CoalQuality quality = mill->getOutletCoalQuality();
                    // 使用磨煤机中的煤量和最大消耗限制中的较小值
                    double availableCoal = std::min(mill->getCoalAmount(), MAX_COAL_PER_MILL);
                    totalPossibleHeatFromBE += availableCoal * quality.calorificValue * 1000; // 转换为kJ
                }
            }
            
            // 计算需要的总热量
            double requiredHeat = totalActualCoal * avgHeatValue * 1000; // kJ
            
            if (totalPossibleHeatFromBE >= requiredHeat * 0.95) { // 允许5%的误差
                // B、E磨煤机能够满足需求
                activeMills = initialMills;
                hasEnoughHeat = true;
                std::cout << "仅B、E磨煤机即可满足热量需求。" << std::endl;
            }
            
            // 如果B、E不足以满足需求，尝试添加D、F
            if (!hasEnoughHeat) {
                std::vector<int> secondaryMills = {1, 4, 3, 5}; // B、E、D、F
                double totalPossibleHeatFromBEDF = totalPossibleHeatFromBE;
                
                for (int millIndex : {3, 5}) { // 添加D、F
                    auto mill = coalMills[millIndex];
                    if (mill->getCoalAmount() >= 6.0) {
                        CoalQuality quality = mill->getOutletCoalQuality();
                        // 使用磨煤机中的煤量和最大消耗限制中的较小值
                        double availableCoal = std::min(mill->getCoalAmount(), MAX_COAL_PER_MILL);
                        totalPossibleHeatFromBEDF += availableCoal * quality.calorificValue * 1000;
                    }
                }
                
                if (totalPossibleHeatFromBEDF >= requiredHeat * 0.95) {
                    activeMills = secondaryMills;
                    hasEnoughHeat = true;
                    std::cout << "B、E、D、F磨煤机满足热量需求。" << std::endl;
                }
            }
            
            // 如果还不够，启动所有磨煤机
            if (!hasEnoughHeat) {
                activeMills = priorityOrder;
                std::cout << "需要启动所有磨煤机才能满足热量需求。" << std::endl;
            }
            
            // 过滤掉煤量不足6吨的磨煤机
            std::vector<int> filteredActiveMills;
            for (int millIndex : activeMills) {
                if (coalMills[millIndex]->getCoalAmount() >= 6.0) {
                    filteredActiveMills.push_back(millIndex);
                }
            }
            activeMills = filteredActiveMills;
            
            // 如果是负荷下降，按照特殊顺序停止磨煤机（A、C→D、F→B、E）
            if (isLoadDecreasing) {
                // 定义停止顺序：A(0), C(2), D(3), F(5), B(1), E(4)
                std::vector<int> stopOrder = {0, 2, 3, 5, 1, 4};
                
                // 计算当前需要减少的磨煤机数量
                int totalRequiredMills = 0;
                double cumulativeHeat = 0;
                const double requiredHeat = totalActualCoal * avgHeatValue * 1000; // kJ
                
                // 按启动优先级计算需要的最少磨煤机数量
                for (int millIndex : priorityOrder) {
                    if (coalMills[millIndex]->getCoalAmount() >= 6.0) {
                        CoalQuality quality = coalMills[millIndex]->getOutletCoalQuality();
                        double availableCoal = std::min(coalMills[millIndex]->getCoalAmount(), MAX_COAL_PER_MILL);
                        cumulativeHeat += availableCoal * quality.calorificValue * 1000;
                        totalRequiredMills++;
                        
                        if (cumulativeHeat >= requiredHeat * 0.95) {
                            break;
                        }
                    }
                }
                
                // 如果当前运行的磨煤机数量多于需要的数量，则按照停止顺序停止多余的磨煤机
                if (activeMills.size() > totalRequiredMills) {
                    int millsToStop = activeMills.size() - totalRequiredMills;
                    std::vector<int> newActiveMills = activeMills;
                    
                    // 按照停止顺序移除磨煤机
                    for (int millIndex : stopOrder) {
                        if (millsToStop <= 0) break;
                        
                        auto it = std::find(newActiveMills.begin(), newActiveMills.end(), millIndex);
                        if (it != newActiveMills.end()) {
                            newActiveMills.erase(it);
                            millsToStop--;
                            std::cout << "负荷下降时按优先级停止磨煤机索引: " << millIndex << std::endl;
                        }
                    }
                    
                    activeMills = newActiveMills;
                }
            }
            
            // 4. 分配煤量，尽量保持一致
            std::vector<double> coalAssignments(NUM_MILLS, 0.0);
            double remainingCoal = totalActualCoal;
            
            if (!activeMills.empty()) {
                // 计算每台磨煤机的理想煤量
                double idealCoalPerMill = totalActualCoal / activeMills.size();
                
                // 调试输出
                std::cout << "调试：使用磨煤机容量 " << CoalMill::CAPACITY << " 吨进行煤量分配" << std::endl;
                
                // 第一次分配：尽量平均分配
                for (int millIndex : activeMills) {
                    auto mill = coalMills[millIndex];
                    double maxPossible = std::min(CoalMill::CAPACITY, mill->getCoalAmount()); // 最多分配到磨煤机容量
                    double assigned = std::min(idealCoalPerMill, maxPossible);
                    assigned = std::max(assigned, 6.0); // 至少分配6吨
                    
                    coalAssignments[millIndex] = assigned;
                    remainingCoal -= assigned;
                }
                
                // 第二次分配：处理剩余煤量
                if (remainingCoal > 0) {
                    for (int millIndex : activeMills) {
                        auto mill = coalMills[millIndex];
                        double availableCapacity = CoalMill::CAPACITY - coalAssignments[millIndex];
                        
                        if (remainingCoal <= 0) break;
                        
                        double extra = std::min(remainingCoal / activeMills.size(), availableCapacity);
                        coalAssignments[millIndex] += extra;
                        remainingCoal -= extra;
                    }
                }
                
                // 第三次分配：分配任何剩余煤量
                if (remainingCoal > 0) {
                    for (int millIndex : activeMills) {
                        auto mill = coalMills[millIndex];
                        double availableCapacity = CoalMill::CAPACITY - coalAssignments[millIndex];
                        
                        if (remainingCoal <= 0) break;
                        
                        double extra = std::min(remainingCoal, availableCapacity);
                        coalAssignments[millIndex] += extra;
                        remainingCoal -= extra;
                    }
                }
            }
            
            // 如果还有剩余煤量但无法分配，输出警告
            if (remainingCoal > 0) {
                std::cout << "警告: 无法完全分配所需煤量，剩余 " << remainingCoal << " 吨" << std::endl;
            }
            
            // 创建磨煤机预测结果
            for (int i = 0; i < NUM_MILLS; ++i) {
                auto mill = coalMills[i];
                MillPredictionResult millResult;
                millResult.millName = mill->getName();
                millResult.coalConsumption = coalAssignments[i];
                millResult.isRunning = (coalAssignments[i] > 0);
                
                // 获取入口煤质（当前磨煤机内煤质）
                millResult.inletCoalQuality = mill->getOutletCoalQuality();
                
                // 预测磨煤机最终状态
                if (millResult.isRunning) {
                    auto predictedMill = mill->predictMillFinalStatus(millResult.coalConsumption);
                    if (predictedMill) {
                        millResult.outletCoalQuality = predictedMill->getOutletCoalQuality();
                        millResult.coalAmountAfter = predictedMill->getCoalAmount();
                    }
                } else {
                    millResult.coalAmountAfter = mill->getCoalAmount();
                }
                
                result.millPredictions.push_back(millResult);
            }
            
            results.push_back(result);
            
            // 更新磨煤机状态，用于下一个时间步的计算
            for (int i = 0; i < NUM_MILLS; ++i) {
                if (coalAssignments[i] > 0) {
                    auto predictedMill = coalMills[i]->predictMillFinalStatus(coalAssignments[i]);
                    if (predictedMill) {
                        // 使用updateMillStatus方法更新磨煤机状态，而不是赋值操作符
                        coalMills[i]->updateMillStatus(predictedMill->getCoalAmount(), predictedMill->getCoalTypeProportions());
                    }
                }
            }
        }
        
        return results;
}
// --------------------------- CoalFeedingPlanner 类实现 ---------------------------

// 构造函数
CoalFeedingPlanner::CoalFeedingPlanner(std::shared_ptr<Boiler> boilerPtr) : boiler(boilerPtr) {
    // 如果共享资源尚未初始化，则初始化
    if (!Boiler::areResourcesInitialized()) {
        Boiler::initializeSharedResources();
    }
}

// 计算当前时刻到指定时间内的总耗煤量
double CoalFeedingPlanner::calculateTotalCoalConsumption(const std::vector<BoilerPredictionResult>& predictions, int hours) {
    double totalConsumption = 0.0;
    
    // 假设每个预测结果代表0.25小时
    int numPredictionsToConsider = hours * 4; // 转换为0.25小时的数量
    int actualPredictionsCount = std::min(numPredictionsToConsider, static_cast<int>(predictions.size()));
    
    for (int i = 0; i < actualPredictionsCount; ++i) {
        const auto& prediction = predictions[i];
        for (const auto& millPrediction : prediction.millPredictions) {
            totalConsumption += millPrediction.coalConsumption;
        }
    }
    
    return totalConsumption;
}

// 检查煤质是否符合要求
bool CoalFeedingPlanner::checkCoalQualityMeetsLimits(const CoalQuality& quality) {
    return (quality.calorificValue >= qualityLimits.minCalorificValue && 
            quality.calorificValue <= qualityLimits.maxCalorificValue &&
            quality.volatileMatter >= qualityLimits.minVolatileMatter &&
            quality.volatileMatter <= qualityLimits.maxVolatileMatter &&
            quality.sulfurContent <= qualityLimits.maxSulfurContent &&
            quality.ashMeltingPoint >= qualityLimits.minAshMeltingPoint);
}

// 生成唯一的计划ID
std::string CoalFeedingPlanner::generatePlanId() {
    // 简单实现：使用当前时间戳和随机数生成唯一ID
    SYSTEMTIME st;
    GetLocalTime(&st);
    
    std::stringstream ss;
    ss << std::setw(4) << std::setfill('0') << st.wYear;
    ss << std::setw(2) << std::setfill('0') << st.wMonth;
    ss << std::setw(2) << std::setfill('0') << st.wDay;
    ss << std::setw(2) << std::setfill('0') << st.wHour;
    ss << std::setw(2) << std::setfill('0') << st.wMinute;
    ss << std::setw(2) << std::setfill('0') << st.wSecond;
    ss << std::setw(3) << std::setfill('0') << st.wMilliseconds;
    
    // 添加随机数以增加唯一性
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(100, 999);
    ss << std::setw(3) << std::setfill('0') << distrib(gen);
    
    return ss.str();
}

// 获取当前时间字符串
std::string CoalFeedingPlanner::getCurrentTimeString() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    
    std::stringstream ss;
    ss << st.wYear << '-' 
       << std::setw(2) << std::setfill('0') << st.wMonth << '-' 
       << std::setw(2) << std::setfill('0') << st.wDay << ' ' 
       << std::setw(2) << std::setfill('0') << st.wHour << ':' 
       << std::setw(2) << std::setfill('0') << st.wMinute << ':' 
       << std::setw(2) << std::setfill('0') << st.wSecond;
    
    return ss.str();
}

// 预测指定时间后的煤量状态
std::vector<MillPredictionResult> CoalFeedingPlanner::predictFutureCoalAmounts(const std::vector<double>& futureLoads, int hours) {
    std::vector<MillPredictionResult> results;
    
    if (!boiler) {
        std::cerr << "错误: 锅炉指针为空" << std::endl;
        return results;
    }
    
    // 调用锅炉的预测方法
    auto predictions = boiler->predictMillConsumptionByLoad(futureLoads);
    
    // 合并所有磨煤机的预测结果
    for (const auto& prediction : predictions) {
        for (const auto& millPrediction : prediction.millPredictions) {
            results.push_back(millPrediction);
        }
    }
    
    return results;
}

// 根据锅炉负荷预测规划上煤作业
std::vector<CoalFeedingPlan> CoalFeedingPlanner::planCoalFeedingOperations(const std::vector<double>& futureLoads, int planningHorizonHours) {
    std::vector<CoalFeedingPlan> plans;
    
    if (!boiler) {
        std::cerr << "错误: 锅炉指针为空" << std::endl;
        return plans;
    }
    
    // 获取预测结果
    auto predictions = boiler->predictMillConsumptionByLoad(futureLoads);
    
    // 计算总耗煤量
    double totalConsumption = calculateTotalCoalConsumption(predictions, planningHorizonHours);
    
    // 检查各磨煤机原煤仓的煤量情况
    const int NUM_MILLS = boiler->getMillCount();
    for (int i = 0; i < NUM_MILLS; ++i) {
        auto mill = boiler->getMill(i);
        if (!mill) continue;
        
        auto bunker = mill->getCorrespondingBunker();
        if (!bunker) continue;
        
        // 检查当前煤量是否充足（例如，低于阈值）
        const double LOW_COAL_THRESHOLD = 50.0; // 低煤量阈值（吨）
        if (bunker->getCurrentAmount() < LOW_COAL_THRESHOLD) {
            // 创建上煤计划
            CoalFeedingPlan plan;
            plan.planId = generatePlanId();
            plan.creationTime = getCurrentTimeString();
            plan.startTime = getCurrentTimeString(); // 立即执行
            
            // 计算需要上煤的数量（补到最高煤量）
            double neededCoal = bunker->getCapacity() - bunker->getCurrentAmount();
            
            // 设置计划参数
            plan.operationType = CoalFeedingOperationType::SILO_TO_BUNKER;
            plan.targetId = i; // 磨煤机ID作为目标ID
            plan.quantity = neededCoal;
            
            // 根据配置选择筒仓
            auto bunkerSource = boiler->getBunkerCoalSource(i);
            auto specificSilos = boiler->getBunkerSpecificSilos(i);
            
            // 选择第一个可用的筒仓作为源
            if (!specificSilos.empty()) {
                plan.sourceId = specificSilos[0];
            } else if (bunkerSource == BunkerCoalSource::ALL_SILOS) {
                plan.sourceId = 0; // 默认使用第一个筒仓
            }
            
            // 添加到计划列表和类的计划集合中
            plans.push_back(plan);
            plannedOperations.push_back(plan);
        }
    }
    
    return plans;
}

// 执行指定的上煤计划
bool CoalFeedingPlanner::executeCoalFeedingPlan(const CoalFeedingPlan& plan) {
    if (!boiler) {
        std::cerr << "错误: 锅炉指针为空" << std::endl;
        return false;
    }
    
    bool success = false;
    
    switch (plan.operationType) {
        case CoalFeedingOperationType::SILO_TO_BUNKER: {
            // 从筒仓到原煤仓的上煤操作
            
            // 修正筒仓索引 - 系统期望索引从1开始，实际使用0，需要加1
            int correctedSiloIndex = plan.sourceId + 1;
            
            // 1. 获取目标筒仓
            auto targetSilo = Boiler::getSilo(correctedSiloIndex);
            if (!targetSilo) {
                std::cerr << "错误: 无效的筒仓索引 " << correctedSiloIndex << " (原始索引: " << plan.sourceId << ")" << std::endl;
                break;
            }
            
            // 2. 检查筒仓余量是否足够
            double actualQuantity = plan.quantity;
            
            if (targetSilo->getCurrentAmount() < actualQuantity) {
                std::cout << "筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex << ")余量不足，需要补充煤。当前余量: " 
                          << targetSilo->getCurrentAmount() << "吨，需要: " << actualQuantity << "吨" << std::endl;
                
                // 3. 从煤场向筒仓补充煤
                // 计算需要补充的煤量（考虑一定的安全余量）
                double neededQuantity = actualQuantity * 1.2; // 补充1.2倍的需求量，确保有足够余量
                
                // 尝试从两个煤场补充煤
                bool supplySuccess = false;
                
                // 先尝试从1号煤场补充
                auto coalYard1 = Boiler::getCoalYard(1);
                if (coalYard1) {
                    // 查找煤场中是否有煤
                    const auto& allCoalTypes = coalYard1->getAllCoalTypes();
                    if (!allCoalTypes.empty()) {
                        // 使用煤场中的第一种煤
                        std::string coalName = allCoalTypes[0]->getName();
                        supplySuccess = coalYard1->supplyCoalToSilo(*targetSilo, coalName, neededQuantity);
                            if (supplySuccess) {
                                std::cout << "成功从1号煤场向筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex 
                                          << ")补充了" << neededQuantity << "吨" << coalName << std::endl;
                            } else {
                                std::cout << "从1号煤场向筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex << ")补充煤失败" << std::endl;
                            }
                    } else {
                        std::cout << "1号煤场中没有任何煤种" << std::endl;
                    }
                }
                
                // 如果1号煤场补充失败，尝试从2号煤场补充
                if (!supplySuccess) {
                    auto coalYard2 = Boiler::getCoalYard(2);
                    if (coalYard2) {
                        // 查找煤场中是否有煤
                        const auto& allCoalTypes = coalYard2->getAllCoalTypes();
                        if (!allCoalTypes.empty()) {
                            // 使用煤场中的第一种煤
                            std::string coalName = allCoalTypes[0]->getName();
                            supplySuccess = coalYard2->supplyCoalToSilo(*targetSilo, coalName, neededQuantity);
                            if (supplySuccess) {
                                std::cout << "成功从2号煤场向筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex 
                                          << ")补充了" << neededQuantity << "吨" << coalName << std::endl;
                            } else {
                                std::cout << "从2号煤场向筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex << ")补充煤失败" << std::endl;
                            }
                        } else {
                            std::cout << "2号煤场中没有任何煤种" << std::endl;
                        }
                    }
                }
                
                if (supplySuccess) {
                    std::cout << "补充煤后，筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex << ")当前煤量: " << targetSilo->getCurrentAmount() << "吨" << std::endl;
                } else {
                    std::cerr << "警告: 无法从煤场向筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex << ")补充煤" << std::endl;
                    
                    // 尝试使用筒仓中现有的全部煤量
                    if (targetSilo->getCurrentAmount() > 0) {
                        actualQuantity = targetSilo->getCurrentAmount();
                        std::cout << "尝试使用筒仓中现有的全部煤量: " << actualQuantity << "吨" << std::endl;
                    } else {
                        std::cerr << "错误: 筒仓为空，无法完成上煤操作" << std::endl;
                        break; // 筒仓为空，无法上煤
                    }
                }
                
                // 再次检查筒仓煤量是否足够
                if (targetSilo->getCurrentAmount() < actualQuantity) {
                    std::cerr << "错误: 即使补充煤后，筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex 
                              << ")煤量仍然不足，当前: " << targetSilo->getCurrentAmount() 
                              << "吨，需要: " << actualQuantity << "吨" << std::endl;
                    break; // 煤量仍然不足，取消上煤操作
                }
            }
            
            // 4. 执行从筒仓向原煤仓的上煤操作
            success = boiler->addCoalToMillBunkerFromSilo(plan.targetId, correctedSiloIndex, actualQuantity);
            if (!success) {
                std::cerr << "从筒仓" << plan.sourceId << "(修正后索引:" << correctedSiloIndex << ")向磨煤机" << plan.targetId << "上煤失败" << std::endl;
                // 显示更详细的错误信息
                auto silo = boiler->getSilo(correctedSiloIndex);
                if (silo) {
                    std::cerr << "  筒仓" << plan.sourceId << "当前煤量: " << silo->getCurrentAmount() << "吨" << std::endl;
                } else {
                    std::cerr << "  筒仓索引" << correctedSiloIndex << "无效，应在1-4之间" << std::endl;
                }
                auto mill = boiler->getMill(plan.targetId);
                if (mill && mill->getCorrespondingBunker()) {
                    std::cerr << "  磨煤机" << plan.targetId << "原煤仓当前煤量: " 
                              << mill->getCorrespondingBunker()->getCurrentAmount() << "吨" << std::endl;
                }
            } else {
                std::cout << "成功从筒仓" << plan.sourceId << "向磨煤机" << plan.targetId 
                          << "上煤" << actualQuantity << "吨" << std::endl;
            }
            break;
        }
        case CoalFeedingOperationType::YARD_TO_SILO: {
            // 从煤场到筒仓的上煤操作
            // 检查煤场是否初始化
            if (Boiler::areResourcesInitialized()) {
                auto silo = Boiler::getSilo(plan.targetId);
                auto coalYard = Boiler::getCoalYard(plan.sourceId);
                
                if (silo && coalYard) {
                    success = coalYard->supplyCoalToSilo(*silo, plan.coalName, plan.quantity);
                }
            }
            break;
        }
        case CoalFeedingOperationType::MIXED_BLENDING: {
            // 混合配煤作业
            // 这里实现从多个筒仓按比例上煤的逻辑
            // 首先获取磨煤机对应的筒仓比例配置
            auto siloRatios = boiler->getBunkerSiloRatio(plan.targetId);
            
            if (!siloRatios.empty()) {
                // 使用锅炉的方法从多个筒仓按比例获取煤
                auto coal = boiler->getCoalFromMultipleSilosWithRatio(plan.targetId, plan.coalName, plan.quantity);
                success = (coal != nullptr);
            }
            break;
        }
    }
    
    // 更新计划状态
    for (auto& op : plannedOperations) {
        if (op.planId == plan.planId) {
            op.isExecuted = true;
            op.executionResult = success ? "成功" : "失败";
            break;
        }
    }
    
    return success;
}

// 获取待执行的作业
std::vector<CoalFeedingPlan> CoalFeedingPlanner::getPendingOperations() const {
    std::vector<CoalFeedingPlan> pending;
    
    for (const auto& plan : plannedOperations) {
        if (!plan.isExecuted) {
            pending.push_back(plan);
        }
    }
    
    return pending;
}

// 获取已执行的作业
std::vector<CoalFeedingPlan> CoalFeedingPlanner::getExecutedOperations() const {
    std::vector<CoalFeedingPlan> executed;
    
    for (const auto& plan : plannedOperations) {
        if (plan.isExecuted) {
            executed.push_back(plan);
        }
    }
    
    return executed;
}

// 取消指定的上煤计划
bool CoalFeedingPlanner::cancelCoalFeedingPlan(const std::string& planId) {
    auto it = std::find_if(plannedOperations.begin(), plannedOperations.end(),
        [&planId](const CoalFeedingPlan& plan) { return plan.planId == planId && !plan.isExecuted; });
    
    if (it != plannedOperations.end()) {
        plannedOperations.erase(it);
        return true;
    }
    
    return false;
}

// 根据负荷变化调整现有计划
void CoalFeedingPlanner::adjustPlansBasedOnLoadChanges(const std::vector<double>& updatedLoads) {
    if (!boiler) {
        std::cerr << "错误: 锅炉指针为空" << std::endl;
        return;
    }
    
    // 取消所有未执行的计划
    std::vector<CoalFeedingPlan> pending = getPendingOperations();
    for (const auto& plan : pending) {
        cancelCoalFeedingPlan(plan.planId);
    }
    
    // 基于新的负荷预测重新生成计划
    planCoalFeedingOperations(updatedLoads, 24); // 假设规划24小时
}

// 检查并预警煤量不足的情况
std::vector<std::string> CoalFeedingPlanner::checkAndAlertCoalShortage(const std::vector<double>& futureLoads) {
    std::vector<std::string> alerts;
    
    if (!boiler) {
        std::cerr << "错误: 锅炉指针为空" << std::endl;
        return alerts;
    }
    
    // 获取预测结果
    auto predictions = boiler->predictMillConsumptionByLoad(futureLoads);
    
    // 检查每个磨煤机的煤量预测
    for (const auto& prediction : predictions) {
        for (const auto& millPrediction : prediction.millPredictions) {
            // 煤量低于警戒线（例如，5吨）
            const double ALERT_THRESHOLD = 5.0;
            if (millPrediction.coalAmountAfter < ALERT_THRESHOLD && millPrediction.isRunning) {
                std::string alert = "警告: " + millPrediction.millName + " 在" + prediction.timeInterval + 
                                   " 时间间隔后的煤量预计不足(" + std::to_string(millPrediction.coalAmountAfter) + "吨)";
                alerts.push_back(alert);
            }
        }
    }
    
    return alerts;
}

// --------------------------- PowerPlant 类实现 ---------------------------

// 构造函数
PowerPlant::PowerPlant(const std::string& name) : name(name) {
    // 初始化4个锅炉
    for (int i = 1; i <= 4; ++i) {
        boilers.push_back(std::make_shared<Boiler>("Boiler" + std::to_string(i)));
    }
    
    // 初始化4个筒仓
    for (int i = 1; i <= 4; ++i) {
        silos.push_back(std::make_shared<Silo>("筒仓" + std::to_string(i), 1500.0));
    }
    
    // 初始化2个煤场
    coalYards.push_back(std::make_shared<CoalYard>());
    coalYards.push_back(std::make_shared<CoalYard>());
}

// 从煤场向筒仓上煤
bool PowerPlant::supplyCoalFromYardToSilo(int yardIndex, int siloIndex, const std::string& coalName, double quantity) {
    if (yardIndex < 0 || yardIndex >= coalYards.size()) {
        std::cout << "煤场索引无效: " << yardIndex << std::endl;
        return false;
    }
    
    if (siloIndex < 0 || siloIndex >= silos.size()) {
        std::cout << "筒仓索引无效: " << siloIndex << std::endl;
        return false;
    }
    
    std::shared_ptr<CoalYard> yard = coalYards[yardIndex];
    std::shared_ptr<Silo> silo = silos[siloIndex];
    
    // 调用煤场的供煤方法
    bool success = yard->supplyCoalToSilo(*silo, coalName, quantity);
    
    if (success) {
        std::cout << "成功从煤场" << (yardIndex + 1) << "向筒仓" << (siloIndex + 1) 
                  << "上煤" << quantity << "吨" << coalName << std::endl;
    } else {
        std::cout << "从煤场" << (yardIndex + 1) << "向筒仓" << (siloIndex + 1) 
                  << "上煤失败" << std::endl;
    }
    
    return success;
}

// 从筒仓向原煤仓上煤
bool PowerPlant::supplyCoalFromSiloToBunker(int boilerIndex, int bunkerIndex, int siloIndex, double quantity) {
    if (boilerIndex < 0 || boilerIndex >= boilers.size()) {
        std::cout << "锅炉索引无效: " << boilerIndex << std::endl;
        return false;
    }
    
    if (siloIndex < 0 || siloIndex >= silos.size()) {
        std::cout << "筒仓索引无效: " << siloIndex << std::endl;
        return false;
    }
    
    std::shared_ptr<Boiler> boiler = boilers[boilerIndex];
    std::shared_ptr<Silo> silo = silos[siloIndex];
    
    // 检查筒仓余量是否足够
    if (silo->getCurrentAmount() < quantity) {
        std::cout << "筒仓" << (siloIndex + 1) << "余量不足，当前余量: " 
                  << silo->getCurrentAmount() << "吨，需要: " << quantity << "吨" << std::endl;
        
        // 尝试从煤场向筒仓补充煤
        double neededQuantity = quantity * 1.2; // 补充1.2倍的需求量，确保有足够余量
        
        // 先尝试从第一个煤场补充
        bool supplySuccess = supplyCoalFromYardToSilo(0, siloIndex, "优质烟煤", neededQuantity);
        
        // 如果第一个煤场补充失败，尝试从第二个煤场补充
        if (!supplySuccess) {
            supplySuccess = supplyCoalFromYardToSilo(1, siloIndex, "优质烟煤", neededQuantity);
        }
        
        if (!supplySuccess) {
            std::cout << "警告: 无法从煤场向筒仓" << (siloIndex + 1) << "补充煤" << std::endl;
            return false;
        }
    }
    
    // 执行从筒仓向原煤仓的上煤操作
    bool success = boiler->addCoalToMillBunkerFromSilo(bunkerIndex, siloIndex + 1, quantity, silo);
    
    if (success) {
        std::cout << "成功从筒仓" << (siloIndex + 1) << "向锅炉" << (boilerIndex + 1) 
                  << "的磨煤机" << bunkerIndex << "上煤" << quantity << "吨" << std::endl;
    } else {
        std::cout << "从筒仓" << (siloIndex + 1) << "向锅炉" << (boilerIndex + 1) 
                  << "的磨煤机" << bunkerIndex << "上煤失败" << std::endl;
    }
    
    return success;
}

// 获取锅炉
std::shared_ptr<Boiler> PowerPlant::getBoiler(int index) {
    if (index >= 0 && index < boilers.size()) {
        return boilers[index];
    }
    return nullptr;
}

// 获取筒仓
std::shared_ptr<Silo> PowerPlant::getSilo(int index) {
    if (index >= 0 && index < silos.size()) {
        return silos[index];
    }
    return nullptr;
}

// 获取煤场
std::shared_ptr<CoalYard> PowerPlant::getCoalYard(int index) {
    if (index >= 0 && index < coalYards.size()) {
        return coalYards[index];
    }
    return nullptr;
}

// 显示电厂状态
void PowerPlant::displayStatus() const {
    std::cout << "电厂 " << name << " 状态:" << std::endl;
    
    // 显示所有煤场状态
    std::cout << "\n煤场状态:" << std::endl;
    for (size_t i = 0; i < coalYards.size(); ++i) {
        std::cout << "煤场 " << (i + 1) << ":" << std::endl;
        coalYards[i]->displayStatus();
        std::cout << std::endl;
    }
    
    // 显示所有筒仓状态
    std::cout << "\n筒仓状态:" << std::endl;
    for (size_t i = 0; i < silos.size(); ++i) {
        std::cout << "筒仓 " << (i + 1) << ":" << std::endl;
        silos[i]->displayStatus();
        std::cout << std::endl;
    }
    
    // 显示所有锅炉状态
    std::cout << "\n锅炉状态:" << std::endl;
    for (size_t i = 0; i < boilers.size(); ++i) {
        std::cout << "锅炉 " << (i + 1) << ":" << std::endl;
        boilers[i]->displayStatus();
        std::cout << "------------------------" << std::endl;
    }
}