#pragma once

// CORE ENGINE public umbrella header.
// Include specific headers from core/<module>/ as they become available.

#include "core/common/Clock.hpp"
#include "core/common/Constraint.hpp"
#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"
#include "core/common/Metadata.hpp"
#include "core/common/Result.hpp"
#include "core/configuration/EngineConfiguration.hpp"
#include "core/events/Event.hpp"
#include "core/queues/FifoQueue.hpp"
#include "core/queues/IQueue.hpp"
#include "core/queues/LifoQueue.hpp"
#include "core/queues/PriorityQueue.hpp"
#include "core/decisions/Decision.hpp"
#include "core/execution/Execution.hpp"
#include "core/resources/Resource.hpp"
#include "core/scheduling/Scheduler.hpp"
#include "core/states/State.hpp"
#include "core/events/EventBus.hpp"
#include "core/events/EventDispatcher.hpp"
#include "core/events/EventHandler.hpp"
#include "core/events/EventRegistry.hpp"
#include "core/events/EventResult.hpp"
#include "core/events/EventType.hpp"
#include "core/version.hpp"
