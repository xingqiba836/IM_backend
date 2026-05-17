#include "ConfigMgr.h"
#include "const.h"

#include <gtest/gtest.h>

TEST(ConfigMgrTest, ReadsGateServerPort)
{
    EXPECT_FALSE(gCfgMgr["GateServer"]["Port"].empty());
}

TEST(ConfigMgrTest, ReadsVarifyServerEndpoint)
{
    EXPECT_FALSE(gCfgMgr["VarifyServer"]["Host"].empty());
    EXPECT_FALSE(gCfgMgr["VarifyServer"]["Port"].empty());
}
