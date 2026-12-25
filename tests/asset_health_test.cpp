#ifdef NDEBUG
#undef NDEBUG
#endif
#include "asset_health.h"
#include <cassert>
int main()
{
    AssetBudget budget;
    budget.directory();
    budget.add(16000, 258);
    assert(budget.peak() < 70000);
    budget.add(16000, 258);
    assert(budget.peak() > 70000);
    AssetRetry retry;
    assert(retry.due(0));
    retry.failed(UINT32_MAX - 100);
    assert(!retry.due(0) && retry.due(30000));
    retry.failed(30000);
    assert(!retry.due(60000) && retry.due(90000));
    retry.failed(90000);
    assert(!retry.due(900000));
}
