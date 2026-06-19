#pragma once
#include "models/Job.h"

// ─────────────────────────────────────────────────────────────────────────────
// RetryManager
// Decides what happens after a job execution fails:
//   - If retries remain  → reschedule the job (returns true)
//   - If retries exhausted→ mark FAILED        (returns false)
// ─────────────────────────────────────────────────────────────────────────────
class RetryManager {
public:
    // Call this after a failed execution.
    // Mutates job.status, job.retryCount, and job.nextRunTime.
    // Returns true  if job was rescheduled for a retry.
    // Returns false if job has been marked FAILED (no more retries).
    static bool handleFailure(Job& job);

    // Convenience: build a RetryPolicy
    static RetryPolicy makePolicy(int maxRetries, int retryDelaySec = 5);
};