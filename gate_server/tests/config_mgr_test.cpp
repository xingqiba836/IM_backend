#include "ConfigMgr.h"
#include "const.h"

#include <gtest/gtest.h>

TEST(ConfigMgrTest, ReadsGateServerPort)
{
    EXPECT_FALSE(ConfigMgr::Inst()["GateServer"]["Port"].empty());
}

TEST(ConfigMgrTest, ReadsVarifyServerEndpoint)
{
    EXPECT_FALSE(ConfigMgr::Inst()["VarifyServer"]["Host"].empty());
    EXPECT_FALSE(ConfigMgr::Inst()["VarifyServer"]["Port"].empty());
}

TEST(ConfigMgrTest, ReadsRedisEndpoint)
{
    EXPECT_FALSE(ConfigMgr::Inst()["Redis"]["Host"].empty());
    EXPECT_FALSE(ConfigMgr::Inst()["Redis"]["Port"].empty());
}
