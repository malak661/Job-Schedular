#include "execution/RetryManager.h"
#include <iostream>
#include <chrono>

bool RetryManager::handleFailure(Job& job) {
    if (job.retryCount < job.retryPolicy.maxRetries) {
        // Still have retries left
        job.retryCount++;
        job.nextRunTime = std::chrono::system_clock::now()
                        + std::chrono::seconds(job.retryPolicy.retryDelaySec);
        job.status = JobStatus::ACTIVE;

        std::cout << "[RetryManager] Job " << job.id
                  << " will retry (" << job.retryCount
                  << "/" << job.retryPolicy.maxRetries
                  << ") in " << job.retryPolicy.retryDelaySec << "s\n";
        return true;   // rescheduled
    }

    // No retries left
    job.status = JobStatus::FAILED;
    std::cout << "[RetryManager] Job " << job.id
              << " FAILED after " << job.retryCount << " retries.\n";
    return false;  // give up
}

RetryPolicy RetryManager::makePolicy(int maxRetries, int retryDelaySec) {
    RetryPolicy p;
    p.maxRetries    = maxRetries;
    p.retryDelaySec = retryDelaySec;
    return p;
}