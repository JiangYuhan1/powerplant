#ifndef COAL_SILO_MODEL_H
#define COAL_SILO_MODEL_H

#include <iostream>
#include <iomanip>
#include <map>
#include <string>
#include <queue>
#include <vector>
#include <memory>
#include <windows.h>  // 用于设置控制台编码

// 煤质信息结构体
struct CoalQuality {
    double calorificValue;   // 热值 (kJ/kg，内部计算使用，显示时转换为kcal/kg)
    double volatileMatter;   // 挥发份 (%)
    double sulfurContent;    // 硫份 (%)
    double ashMeltingPoint;  // 灰熔点 (℃)
    
    // 构造函数
    CoalQuality(double cv = 0.0, double vm = 0.0, double sc = 0.0, double amp = 0.0)
        : calorificValue(cv), volatileMatter(vm), sulfurContent(sc), ashMeltingPoint(amp) {}
};

// 磨煤机预测信息结构体
struct MillPredictionResult {
    std::string millName;           // 磨煤机名称
    double coalConsumption;         // 0.25小时燃煤量（吨）
    CoalQuality inletCoalQuality;   // 入口煤质
    CoalQuality outletCoalQuality;  // 出口煤质
    double coalAmountAfter;         // 预测后的煤量
    bool isRunning;                 // 是否运行
    
    // 构造函数
    MillPredictionResult(
        std::string name = "", 
        double consumption = 0.0,
        CoalQuality inlet = CoalQuality(),
        CoalQuality outlet = CoalQuality(),
        double amountAfter = 0.0,
        bool running = false
    ) : millName(name), coalConsumption(consumption), inletCoalQuality(inlet), 
        outletCoalQuality(outlet), coalAmountAfter(amountAfter), isRunning(running) {}
};

// 锅炉预测结果结构体
struct BoilerPredictionResult {
    std::string timeInterval;                           // 时间间隔标识
    double loadMW;                                      // 该时间间隔的负荷(MW)
    std::vector<MillPredictionResult> millPredictions;  // 各磨煤机预测结果
    
    // 构造函数
    BoilerPredictionResult(std::string interval = "", double load = 0.0)
        : timeInterval(interval), loadMW(load) {}
};

// 煤种类
class Coal {
private:
    std::string name;        // 煤种名称
    CoalQuality quality;     // 煤质信息
    double quantity;         // 数量 (吨)

public:
    Coal(std::string name, double calorificValue, double volatileMatter, 
         double sulfurContent, double ashMeltingPoint, double quantity)
        : name(name), quality(calorificValue, volatileMatter, sulfurContent, ashMeltingPoint), quantity(quantity) {}
    
    // 构造函数 - 直接使用CoalQuality
    Coal(std::string name, const CoalQuality& coalQuality, double quantity)
        : name(name), quality(coalQuality), quantity(quantity) {}

    // 获取煤种信息的方法
    std::string getName() const { return name; }
    double getCalorificValue() const { return quality.calorificValue; }
    double getVolatileMatter() const { return quality.volatileMatter; }
    double getSulfurContent() const { return quality.sulfurContent; }
    double getAshMeltingPoint() const { return quality.ashMeltingPoint; }
    double getQuantity() const { return quantity; }
    void setQuantity(double q) { quantity = q; }
    
    // 获取煤质信息
    const CoalQuality& getQuality() const { return quality; }
    void setQuality(const CoalQuality& q) { quality = q; }
    
    // 显示煤种信息
    void displayInfo() const;
};

// 筒仓上煤来源枚举
enum class SiloCoalSource {
    YARD1_ONLY,      // 仅1号煤场
    YARD2_ONLY,      // 仅2号煤场
    BOTH_YARDS       // 同时从1号和2号煤场
};

// 筒仓类
class Silo {
private:
    std::queue<std::shared_ptr<Coal>> coalQueue;  // 煤种队列
    double capacity;                              // 筒仓容量 (吨)
    double currentAmount;                         // 当前存储量 (吨)
    std::string name;                             // 筒仓名称
    SiloCoalSource coalSource;                    // 上煤来源配置
    
    // 煤场配煤比例 - 当从多个煤场获取煤炭时使用
    double yard1Ratio;                            // 1号煤场配煤比例
    double yard2Ratio;                            // 2号煤场配煤比例

public:
    Silo(std::string name, double capacity);

    // 进煤
    bool addCoal(std::shared_ptr<Coal> coal);

    // 出煤
    std::shared_ptr<Coal> releaseCoal(double quantity);

    // 显示筒仓状态
    void displayStatus() const;
    
    // 获取当前存储量
    double getCurrentAmount() const { return currentAmount; }
    // 获取筒仓名称
    std::string getName() const { return name; }
    
    // 清空筒仓内的所有煤
    void emptySilo();
    
    // 获取筒仓中的所有煤种信息（用于UI显示）
    std::vector<std::pair<std::string, double>> getAllCoalTypes() const {
        std::vector<std::pair<std::string, double>> result;
        std::queue<std::shared_ptr<Coal>> tempQueue = coalQueue;
        while (!tempQueue.empty()) {
            result.push_back({tempQueue.front()->getName(), tempQueue.front()->getQuantity()});
            tempQueue.pop();
        }
        return result;
    }
    
    // 设置上煤来源
    void setCoalSource(SiloCoalSource source) { coalSource = source; }
    
    // 获取上煤来源
    SiloCoalSource getCoalSource() const { return coalSource; }
    
    // 设置煤场配煤比例
    void setCoalYardRatio(double yard1Ratio, double yard2Ratio);
    
    // 获取煤场配煤比例
    double getYard1Ratio() const { return yard1Ratio; }
    double getYard2Ratio() const { return yard2Ratio; }
    
    // 从煤场按配置和比例获取煤炭
    std::shared_ptr<Coal> getCoalFromYardsAccordingToConfig(const std::string& coalName, double quantity, std::shared_ptr<CoalYard> yard1, std::shared_ptr<CoalYard> yard2);
};

// 煤场类
class CoalYard {
private:
    std::vector<std::shared_ptr<Coal>> coalTypes;  // 煤场中的煤种

public:
    // 添加煤种 - 查找是否有相同名称和参数的煤，如果有则累加煤量
    void addCoalType(std::shared_ptr<Coal> coal);

    // 向筒仓供煤
    bool supplyCoalToSilo(Silo& silo, const std::string& coalName, double quantity);

    // 显示煤场状态
    void displayStatus() const;
    
    // 清空煤场中的所有煤
    void emptyCoalYard();
    
    // 获取所有煤种名称
    std::vector<std::string> getAllCoalNames() const;
    
    // 获取所有煤种
    const std::vector<std::shared_ptr<Coal>>& getAllCoalTypes() const { return coalTypes; }
    
    // 检查煤种是否存在且数量足够
    bool checkCoalAvailability(const std::string& coalName, double quantity) const;
    
    // 从煤场放出特定煤种的煤
    std::shared_ptr<Coal> releaseCoal(const std::string& coalName, double quantity);
};

// 原煤仓类
class RawCoalBunker {
private:
    std::vector<std::shared_ptr<Coal>> receivedCoal;  // 接收的煤
    double capacity;                                  // 容量
    double currentAmount;                             // 当前存储量
    std::string name;                                  

public:
    RawCoalBunker(std::string name, double capacity);

    // 接收来自筒仓的煤
    bool receiveCoal(std::shared_ptr<Coal> coal);

    // 获取原煤仓中存储的煤种信息
    std::vector<std::shared_ptr<Coal>> getCoalTypes() const { return receivedCoal; }

    // 显示原煤仓状态
    std::shared_ptr<Coal> releaseCoal(double quantity);

    // 显示原煤仓状态
    void displayStatus() const;

    // 获取当前存储量
    double getCurrentAmount() const { return currentAmount; }
    // 获取最大容量
    double getCapacity() const { return capacity; }
    // 获取原煤仓名称
    std::string getName() const { return name; }
    
    // 清空原煤仓内的所有煤
    void emptyBunker();
};

// 磨煤机类
class CoalMill {
private:
    std::string name;                                  // 磨煤机名称
    double coalAmount;                                 // 当前存煤量
    std::shared_ptr<RawCoalBunker> correspondingBunker; // 对应的原煤仓
    std::vector<std::pair<std::shared_ptr<Coal>, double>> coalTypeProportions; // 煤种及其煤量

public:
    static const double CAPACITY;                 // 运行容量30吨，也是最大容量
    CoalMill(std::string name, double bunkerCapacity = 500.0);

    // 获取对应的原煤仓
    std::shared_ptr<RawCoalBunker> getCorrespondingBunker() const { return correspondingBunker; }
    
    // 获取煤种及其占比
    const std::vector<std::pair<std::shared_ptr<Coal>, double>>& getCoalTypeProportions() const { return coalTypeProportions; }
    
    // 更新磨煤机状态
    void updateMillStatus(double newCoalAmount, const std::vector<std::pair<std::shared_ptr<Coal>, double>>& newProportions);

    // 从原煤仓取煤
    bool takeCoalFromBunker(double quantity);

    // 更新煤种占比
    void updateCoalTypeQuantity(std::shared_ptr<Coal> newCoal);
    
    // 预测0.25小时后磨煤机最终状态
    std::shared_ptr<CoalMill> predictMillFinalStatus(double hourlyConsumption);
    
    // 显示磨煤机状态
    void displayStatus() const;
    
    // 显示磨煤机出口煤质情况（加权平均值）
    // 返回加权平均煤质
    CoalQuality getOutletCoalQuality() const;
    
    // 显示出口煤质情况（使用getOutletCoalQuality获取数据）
    void displayOutletCoalQuality() const;

    // 获取磨煤机名称
    std::string getName() const { return name; }
    // 获取当前存煤量
    double getCoalAmount() const { return coalAmount; }

};

// 原煤仓上煤来源枚举
enum class BunkerCoalSource {
    SPECIFIC_SILO,    // 指定单个筒仓
    MULTIPLE_SILOS,   // 指定多个筒仓
    ALL_SILOS         // 所有4个筒仓
};

// 电厂类
class PowerPlant {
private:
    std::string name;                                  // 电厂名称
    std::vector<std::shared_ptr<Boiler>> boilers;      // 锅炉集合（4个）
    std::vector<std::shared_ptr<Silo>> silos;          // 筒仓集合（4个）
    std::vector<std::shared_ptr<CoalYard>> coalYards;  // 煤场集合（2个）

public:
    PowerPlant(std::string name);
    
    // 初始化电厂资源
    void initializeResources();
    
    // 从煤场向筒仓上煤
    bool supplyCoalFromYardToSilo(int yardIndex, int siloIndex, const std::string& coalName, double quantity);
    
    // 从筒仓向原煤仓上煤
    bool supplyCoalFromSiloToBunker(int boilerIndex, int siloIndex, int millIndex, double quantity);
    
    // 显示电厂状态
    void displayStatus() const;
    
    // 获取锅炉
    std::shared_ptr<Boiler> getBoiler(int index);
    
    // 获取筒仓
    std::shared_ptr<Silo> getSilo(int index);
    
    // 获取煤场
    std::shared_ptr<CoalYard> getCoalYard(int index);
    
    // 获取电厂名称
    std::string getName() const { return name; }
};

// 锅炉类
class Boiler {
private:
    std::string name;                                  // 锅炉名称
    std::vector<std::shared_ptr<CoalMill>> coalMills;  // 磨煤机集合
    const int NUM_MILLS = 6;                           // 磨煤机数量
    double lastLoad;                                   // 上一个时间步的负荷值
    
    // 原煤仓上煤来源配置
    std::map<int, BunkerCoalSource> bunkerCoalSourceConfig;         // 每个磨煤机对应的原煤仓上煤来源
    std::map<int, std::vector<int>> bunkerSpecificSilosConfig;      // 每个磨煤机对应的具体筒仓列表
    std::map<int, std::map<int, double>> bunkerSiloRatioConfig;     // 每个磨煤机对应的筒仓配煤比例 <磨煤机索引, <筒仓索引, 比例>>

public:
    Boiler(std::string name, double bunkerCapacity = 500.0);
    
    // 向指定磨煤机对应的原煤仓添加煤
    bool addCoalToMillBunker(int millIndex, std::shared_ptr<Coal> coal);
    
    // 从指定筒仓向指定磨煤机供煤
    bool addCoalToMillBunkerFromSilo(int millIndex, std::shared_ptr<Silo> silo, double quantity);
    
    // 显示锅炉状态
    void displayStatus() const;

    // 获取锅炉名称
    std::string getName() const { return name; }
    // 获取磨煤机数量
    int getMillCount() const { return NUM_MILLS; }
    // 获取磨煤机
    std::shared_ptr<CoalMill> getMill(int index);
    
    // 根据未来负荷预测值预测各磨煤机每0.25小时燃煤量及煤质变化情况
    // 对外提供的预测方法，使用副本避免修改原始状态
    std::vector<BoilerPredictionResult> predictMillConsumptionByLoad(const std::vector<double>& futureLoads);
    
    // 内部实际预测方法，会修改调用它的锅炉实例的状态
    std::vector<BoilerPredictionResult> actualPredictMillConsumptionByLoad(const std::vector<double>& futureLoads);
    
    // 设置原煤仓上煤来源配置（指定单个筒仓）
    void setBunkerCoalSourceToSpecificSilo(int millIndex, int siloIndex);
    
    // 设置原煤仓上煤来源配置（指定多个筒仓）
    void setBunkerCoalSourceToMultipleSilos(int millIndex, const std::vector<int>& siloIndices);
    
    // 设置原煤仓上煤来源配置（所有筒仓）
    void setBunkerCoalSourceToAllSilos(int millIndex);
    
    // 获取原煤仓上煤来源配置
    BunkerCoalSource getBunkerCoalSource(int millIndex) const;
    
    // 获取指定原煤仓对应的具体筒仓列表
    std::vector<int> getBunkerSpecificSilos(int millIndex) const;
    
    // 设置原煤仓从多个筒仓的配煤比例
    void setBunkerSiloRatio(int millIndex, const std::map<int, double>& siloRatios);
    
    // 获取原煤仓从多个筒仓的配煤比例
    std::map<int, double> getBunkerSiloRatio(int millIndex) const;
    
    // 从多个筒仓按比例获取煤炭并混合
    std::shared_ptr<Coal> getCoalFromMultipleSilosWithRatio(int millIndex, const std::string& coalName, double quantity);
    
    // 获取筒仓
    static std::shared_ptr<Silo> getSilo(int siloIndex);
    
    // 检查共享资源是否已初始化
    static bool areResourcesInitialized();
    
    // 初始化共享资源
    static void initializeSharedResources();
    
    // 复制构造函数，用于创建锅炉副本
    Boiler(const Boiler& other);
    
    // 为指定磨煤机获取煤炭
    std::shared_ptr<Coal> getCoalForMill(int millIndex, const std::string& coalName, double quantity);
};

// 煤质参数限制结构体
struct CoalQualityLimits {
    double minCalorificValue;   // 最小热值 (kJ/kg)
    double maxCalorificValue;   // 最大热值 (kJ/kg)
    double minVolatileMatter;   // 最小挥发份 (%)
    double maxVolatileMatter;   // 最大挥发份 (%)
    double maxSulfurContent;    // 最大硫份 (%)
    double minAshMeltingPoint;  // 最小灰熔点 (℃)
    
    // 构造函数
    CoalQualityLimits(
        double minCV = 18000.0, double maxCV = 25000.0,
        double minVM = 20.0, double maxVM = 40.0,
        double maxSC = 1.5, double minAMP = 1200.0
    ) : minCalorificValue(minCV), maxCalorificValue(maxCV),
        minVolatileMatter(minVM), maxVolatileMatter(maxVM),
        maxSulfurContent(maxSC), minAshMeltingPoint(minAMP) {}
};

// 上煤作业类型枚举
enum class CoalFeedingOperationType {
    SILO_TO_BUNKER,      // 从筒仓到原煤仓
    YARD_TO_SILO,        // 从煤场到筒仓
    MIXED_BLENDING       // 混合配煤作业
};

// 上煤计划结构体
struct CoalFeedingPlan {
    std::string planId;                       // 计划唯一标识
    std::string creationTime;                 // 创建时间
    std::string startTime;                    // 计划开始时间
    std::string endTime;                      // 计划结束时间
    CoalFeedingOperationType operationType;   // 作业类型
    int sourceId;                             // 源（筒仓/煤场）ID
    int targetId;                             // 目标（原煤仓/筒仓）ID
    std::string coalName;                     // 煤种名称
    double quantity;                          // 煤量（吨）
    bool isExecuted;                          // 是否已执行
    std::string executionResult;              // 执行结果描述
    
    // 构造函数
    CoalFeedingPlan(
        std::string id = "",
        std::string creation = "",
        std::string start = "",
        std::string end = "",
        CoalFeedingOperationType type = CoalFeedingOperationType::SILO_TO_BUNKER,
        int srcId = 0,
        int tgtId = 0,
        std::string coal = "",
        double qty = 0.0
    ) : planId(id), creationTime(creation), startTime(start), endTime(end),
        operationType(type), sourceId(srcId), targetId(tgtId),
        coalName(coal), quantity(qty), isExecuted(false), executionResult("") {}
};

// 上煤规划器类
class CoalFeedingPlanner {
private:
    std::shared_ptr<Boiler> boiler;               // 关联的锅炉
    CoalQualityLimits qualityLimits;              // 煤质参数限制
    std::vector<CoalFeedingPlan> plannedOperations; // 规划的作业列表
    
    // 计算当前时刻到指定时间内的总耗煤量
    double calculateTotalCoalConsumption(const std::vector<BoilerPredictionResult>& predictions, int hours);
    
    // 检查煤质是否符合要求
    bool checkCoalQualityMeetsLimits(const CoalQuality& quality);
    
    // 生成唯一的计划ID
    std::string generatePlanId();
    
    // 获取当前时间字符串
    std::string getCurrentTimeString();
    
    // 预测指定时间后的煤量状态
    std::vector<MillPredictionResult> predictFutureCoalAmounts(const std::vector<double>& futureLoads, int hours);

public:
    CoalFeedingPlanner(std::shared_ptr<Boiler> boilerPtr);
    
    // 设置煤质参数限制
    void setQualityLimits(const CoalQualityLimits& limits) { qualityLimits = limits; }
    
    // 获取煤质参数限制
    const CoalQualityLimits& getQualityLimits() const { return qualityLimits; }
    
    // 根据锅炉负荷预测规划上煤作业
    std::vector<CoalFeedingPlan> planCoalFeedingOperations(const std::vector<double>& futureLoads, int planningHorizonHours);
    
    // 执行指定的上煤计划
    bool executeCoalFeedingPlan(const CoalFeedingPlan& plan);
    
    // 获取所有规划的作业
    const std::vector<CoalFeedingPlan>& getPlannedOperations() const { return plannedOperations; }
    
    // 获取待执行的作业
    std::vector<CoalFeedingPlan> getPendingOperations() const;
    
    // 获取已执行的作业
    std::vector<CoalFeedingPlan> getExecutedOperations() const;
    
    // 取消指定的上煤计划
    bool cancelCoalFeedingPlan(const std::string& planId);
    
    // 根据负荷变化调整现有计划
    void adjustPlansBasedOnLoadChanges(const std::vector<double>& updatedLoads);
    
    // 检查并预警煤量不足的情况
    std::vector<std::string> checkAndAlertCoalShortage(const std::vector<double>& futureLoads);
};

#endif // COAL_SILO_MODEL_H