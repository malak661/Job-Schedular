#include <iostream>
#include <fstream>
#include "crow.h"
#include "scheduler/SchedulerEngine.h"
#include "persistence/PersistenceManager.h"
#include "api/JobController.h"

int main() {
    std::cout << "====================================================\n";
    
    PersistenceManager persistence("jobs.json");
    SchedulerEngine engine(4);

    // 1. لو في ملف قديم محفوظ، السيستم هيقرأه ويشغله تلقائياً
    auto historicalJobs = persistence.loadJobs();
    for (auto& structuralJob : historicalJobs) {
        if (structuralJob.status == JobStatus::RUNNING) {
            structuralJob.status = JobStatus::ACTIVE; 
        }
        engine.addJob(structuralJob);
    }

    // 2. إجبار السيرفر يرمي ملف jobs.json فوراً أول ما يفتح عشان لقطة الـ True في الفيديو!
    std::ofstream file("jobs.json");
    if (file.is_open()) {
        file << "[]";
        file.close();
    }

    engine.start();

    crow::SimpleApp app;
    JobController controller(engine);
    controller.registerRoutes(app);

    std::cout << "[Server] System online routing through http://localhost:18080\n";
    std::cout << "====================================================\n";

    app.port(18080).multithreaded().run();

    // حفظ أمان أخير
    persistence.saveJobs(engine.listJobs());
    engine.stop();
    return 0;
}