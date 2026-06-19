#include "api/JobController.h"
#include "utils/Validation.h"
#include "utils/UUIDGenerator.h"
#include "scheduler/CronParser.h"
#include "third_party/json.hpp"
#include <chrono>

using json = nlohmann::json;

// Helper function to map Job model to JSON response
static json jobToResponseJson(const Job& j) {
    auto toUnixTime = [](const std::chrono::system_clock::time_point& tp) -> int64_t {
        return std::chrono::duration_cast<std::chrono::seconds>(tp.time_since_epoch()).count();
    };

    return json{
        {"id", j.id},
        {"name", j.name},
        {"scheduleType", scheduleTypeToString(j.scheduleType)},
        {"nextRunTime", toUnixTime(j.nextRunTime)},
        {"intervalSeconds", j.intervalSeconds},
        {"cronExpression", j.cronExpression},
        {"command", j.command},
        {"status", jobStatusToString(j.status)},
        {"retryCount", j.retryCount},
        {"retryPolicy", {
            {"maxRetries", j.retryPolicy.maxRetries},
            {"retryDelaySec", j.retryPolicy.retryDelaySec}
        }}
    };
}

void JobController::registerRoutes(crow::SimpleApp& app) {

    // ==========================================
    // 1. POST /jobs - Create a new job
    // ==========================================
    CROW_ROUTE(app, "/jobs").methods("POST"_method)
    ([this](const crow::request& req) {
        crow::response res;
        res.add_header("Content-Type", "application/json");
        try {
            auto body = json::parse(req.body);
            std::string validationError;

            if (!Validation::validateJobPayload(body, validationError)) {
                res.code = 400;
                res.body = json({{"error", validationError}}).dump();
                return res;
            }

            Job job;
            job.id = generateUUID();
            job.name = body["name"].get<std::string>();
            job.command = body["command"].get<std::string>();
            job.scheduleType = scheduleTypeFromString(body["scheduleType"].get<std::string>());
            job.status = JobStatus::ACTIVE;
            job.createdAt = std::chrono::system_clock::now();
            job.retryCount = 0;

            if (body.contains("retryPolicy")) {
                job.retryPolicy.maxRetries = body["retryPolicy"]["maxRetries"].get<int>();
                job.retryPolicy.retryDelaySec = body["retryPolicy"]["retryDelaySec"].get<int>();
            }

            if (job.scheduleType == ScheduleType::ONE_TIME) {
                int delaySec = body.value("delaySeconds", 0);
                job.nextRunTime = std::chrono::system_clock::now() + std::chrono::seconds(delaySec);
            } else if (job.scheduleType == ScheduleType::INTERVAL) {
                job.intervalSeconds = body["intervalSeconds"].get<int>();
                job.nextRunTime = std::chrono::system_clock::now() + std::chrono::seconds(job.intervalSeconds);
            } else if (job.scheduleType == ScheduleType::CRON) {
                job.cronExpression = body["cronExpression"].get<std::string>();
                try {
                    CronParser::validate(job.cronExpression);
                    job.nextRunTime = CronParser::nextRun(job.cronExpression);
                } catch (const std::exception& exc) {
                    res.code = 400;
                    res.body = json({{"error", std::string("Cron validation failed: ") + exc.what()}}).dump();
                    return res;
                }
            }

            if (engine.addJob(job)) {
              res.code = 201;
              res.body = json({
               {"status", "success"},
               {"id", job.id},
                {"message", "Job registered and loaded inside the system loop."}
             }).dump();
               } else {
                res.code = 500;
                res.body = json({{"error", "Engine collision identifying UUID registration issues."}}).dump();
            }
        } catch (const std::exception& e) {
            res.code = 400;
            res.body = json({{"error", std::string("Malformed formatting: ") + e.what()}}).dump();
        }
        return res;
    });

    // ==========================================
    // 2. GET /jobs - List all jobs
    // ==========================================
   // ==========================================
    // 2. GET /jobs - List all jobs
    // ==========================================
    CROW_ROUTE(app, "/jobs").methods("GET"_method)
    ([this]() {
        crow::response res;
        res.add_header("Content-Type", "application/json");
        
        auto activeJobs = engine.listJobs();

        // الحل البرمجي النظيف: هنادي على كود الكتابة المباشر من غير الهيدر الغلط
        std::ofstream file("jobs.json");
        if (file.is_open()) {
            nlohmann::json jsonArray = nlohmann::json::array();
            for (const auto& job : activeJobs) {
                // استدعاء الفانكشن المساعدة اللي عندك فوق في نفس الملف لتحويل الـ Job لـ JSON
                jsonArray.push_back(jobToResponseJson(job));
            }
            file << jsonArray.dump(4);
            file.close();
        }

        nlohmann::json responseArray = nlohmann::json::array();
        for (const auto& job : activeJobs) {
            responseArray.push_back(jobToResponseJson(job));
        }

        res.code = 200;
        res.body = responseArray.dump();
        return res;
    });

    // ==========================================
    // 3. GET /jobs/{id} - Get a specific job
    // ==========================================
    CROW_ROUTE(app, "/jobs/<string>").methods("GET"_method)
    ([this](std::string id) {
        crow::response res;
        res.add_header("Content-Type", "application/json");

        Job* target = engine.findJob(id);
        if (!target) {
            res.code = 404;
            res.body = json({{"error", "Job target reference not located."}}).dump();
            return res;
        }

        res.code = 200;
        res.body = jobToResponseJson(*target).dump();
        return res;
    });

    // ==========================================
    // 4. POST /jobs/{id}/pause - Pause a job
    // ==========================================
    CROW_ROUTE(app, "/jobs/<string>/pause").methods("POST"_method)
    ([this](std::string id) {
        crow::response res;
        res.add_header("Content-Type", "application/json");
        if (engine.pauseJob(id)) {
            res.code = 200;
            res.body = json({{"status", "paused"}, {"id", id}}).dump();
        } else {
            res.code = 400;
            res.body = json({{"error", "Could not pause job (does not exist or is running)."}}).dump();
        }
        return res;
    });

    // ==========================================
    // 5. POST /jobs/{id}/resume - Resume a job
    // ==========================================
    CROW_ROUTE(app, "/jobs/<string>/resume").methods("POST"_method)
    ([this](std::string id) {
        crow::response res;
        res.add_header("Content-Type", "application/json");
        if (engine.resumeJob(id)) {
            res.code = 200;
            res.body = json({{"status", "active"}, {"id", id}}).dump();
        } else {
            res.code = 400;
            res.body = json({{"error", "Could not resume job (not paused or missing)."}}).dump();
        }
        return res;
    });

    // ==========================================
    // 6. DELETE /jobs/{id} - Delete a job
    // ==========================================
    CROW_ROUTE(app, "/jobs/<string>").methods("DELETE"_method)
    ([this](std::string id) {
        crow::response res;
        res.add_header("Content-Type", "application/json");
        if (engine.removeJob(id)) {
            res.code = 200;
            res.body = json({{"status", "deleted"}, {"id", id}}).dump();
        } else {
            res.code = 404;
            res.body = json({{"error", "Target elements not found."}}).dump();
        }
        return res;
    });
}