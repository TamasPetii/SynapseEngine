// Copyright (C) 2026 Tamás Péter
// This file is part of SynapseEngine.
//
// SynapseEngine is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// SynapseEngine is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with SynapseEngine. If not, see <https://www.gnu.org/licenses/>.

#include "JobSystemTaskflow.h"
#include <new>

namespace Syn
{
    JobSystemTaskflow::JobSystemTaskflow(tf::Executor& executor, JPH::uint inMaxJobs, JPH::uint inMaxBarriers)
        : JPH::JobSystemWithBarrier(inMaxBarriers)
        , mExecutor(executor)
    {
        mJobStorage.resize(inMaxJobs);
        mFreeJobs.reserve(inMaxJobs);

        for (JPH::uint i = 0; i < inMaxJobs; ++i)
        {
            mFreeJobs.push_back(reinterpret_cast<Job*>(mJobStorage[i].data));
        }
    }

    JobSystemTaskflow::~JobSystemTaskflow()
    {
    }

    int  JobSystemTaskflow::GetMaxConcurrency() const
    {
        return static_cast<int>(mExecutor.num_workers());
    }

    JPH::JobHandle JobSystemTaskflow::CreateJob(const char* inName, JPH::ColorArg inColor, const JobFunction& inJobFunction, JPH::uint32 inNumDependencies)
    {
        Job* job = nullptr;

        {
            std::lock_guard<std::mutex> lock(mJobsMutex);

            if (!mFreeJobs.empty())
            {
                job = mFreeJobs.back();
                mFreeJobs.pop_back();
            }
        }

        JPH_ASSERT(job != nullptr);

        if (job == nullptr)
        {
            std::terminate();
        }

        ::new (job) Job(inName, inColor, this, inJobFunction, inNumDependencies);
        JPH::JobHandle handle(job);

        if (inNumDependencies == 0)
        {
            QueueJob(job);
        }

        return handle;
    }

    void JobSystemTaskflow::CreateJobs(const char* inName, JPH::ColorArg inColor, const JobFunction& inJobFunction, JPH::JobHandle* outJobs, JPH::uint32 inNumJobs, JPH::uint32 inNumDependencies)
    {
        if (inNumJobs == 0)
        {
            return;
        }

        Job** jobs = static_cast<Job**>(JPH_STACK_ALLOC(inNumJobs * sizeof(Job*)));

        {
            std::lock_guard<std::mutex> lock(mJobsMutex);

            JPH_ASSERT(mFreeJobs.size() >= inNumJobs);

            if (mFreeJobs.size() < inNumJobs)
            {
                std::terminate();
            }

            for (JPH::uint32 i = 0; i < inNumJobs; ++i)
            {
                jobs[i] = mFreeJobs.back();
                mFreeJobs.pop_back();
            }
        }

        for (JPH::uint32 i = 0; i < inNumJobs; ++i)
        {
            ::new (jobs[i]) Job(inName, inColor, this, inJobFunction, inNumDependencies);
            outJobs[i] = JPH::JobHandle(jobs[i]);
        }

        if (inNumDependencies == 0)
        {
            QueueJobs(jobs, inNumJobs);
        }
    }

    void  JobSystemTaskflow::FreeJob(Job* inJob)
    {
        if (inJob == nullptr)
            return;

        inJob->~Job();

        {
            std::lock_guard<std::mutex> lock(mJobsMutex);
            mFreeJobs.push_back(inJob);
        }
    }

    void JobSystemTaskflow::QueueJob(Job* inJob)
    {
        JPH_ASSERT(inJob != nullptr);

        inJob->AddRef();

        mExecutor.silent_async([inJob]()
            {
                try
                {
                    inJob->Execute();
                }
                catch (...)
                {
                    JPH_ASSERT(false);
                }

                inJob->Release();
            });
    }

    void JobSystemTaskflow::QueueJobs(Job** inJobs, JPH::uint inNumJobs)
    {
        for (JPH::uint i = 0; i < inNumJobs; ++i)
        {
            QueueJob(inJobs[i]);
        }
    }
}