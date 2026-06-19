#include "crow.h"
#include "scheduler/SchedulerEngine.h"

class JobController {
private:
    SchedulerEngine& engine;

public:
    explicit JobController(SchedulerEngine& schedEngine) : engine(schedEngine) {}
    
    // Mount endpoints directly onto Crow application instances
    void registerRoutes(crow::SimpleApp& app);
};