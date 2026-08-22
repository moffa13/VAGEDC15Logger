#include "MeasurementCatalog.h"

#include <sstream>
#include <gtest/gtest.h>

TEST(CatalogTest, CheckCorrectCatalog)
{

	std::istringstream in{
		"0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
		"0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp\n"
		"0x000B; ldmP_Llin; xcdCARBD; Boost / intake manifold pressure - actual value; boost-value\n"
		"0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n"
		"0x000D; fgmFGAKT; xcdCARBV; Current vehicle speed - actual value; vehicle-speed\n"

	};

	EXPECT_NO_THROW(MeasurementCatalog c{ in });

}


TEST(CatalogTest, CheckAliasAsBoschIdToSameBoschId)
{

	std::istringstream in{
		"0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
		"0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp\n"
		"0x000B; ldmP_Llin; xcdCARBD; Boost / intake manifold pressure - actual value; boost-value\n"
		"0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n"
		"0x000D; fgmFGAKT; xcdCARBV; Current vehicle speed - actual value; vehicle-speed\n"
		"0x0F10; dzmNmit; xcdUMRN; Regime moteur; dzmNmit\n"
	};

	EXPECT_NO_THROW(MeasurementCatalog c{ in });

}

TEST(CatalogTest, CheckNoBoschIdAsAnAliasToDifferentBoschIdDeclaredBefore)
{

	// mrmCLV has alias anmwtf
	std::istringstream in{
		"0x0004; mrmCLV; xcdCARBM; Calculated engine load; anmWTF\n"
		"0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp\n"
		"0x000B; ldmP_Llin; xcdCARBD; Boost / intake manifold pressure - actual value; boost-value\n"
		"0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n"
		"0x000D; fgmFGAKT; xcdCARBV; Current vehicle speed - actual value; vehicle-speed\n"

	};

	EXPECT_ANY_THROW(MeasurementCatalog c{ in });

}


TEST(CatalogTest, CheckNoBoschIdAsAnAliasToDifferentBoschIdDeclaredAfter)
{
	// anmwtf has alias mrmclv
	std::istringstream in{
		"0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
		"0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp|mrmCLV\n"
		"0x000B; ldmP_Llin; xcdCARBD; Boost / intake manifold pressure - actual value; boost-value\n"
		"0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n"
		"0x000D; fgmFGAKT; xcdCARBV; Current vehicle speed - actual value; vehicle-speed\n"

	};

	EXPECT_ANY_THROW(MeasurementCatalog c{ in });

}

TEST(CatalogTest, CheckNoSameAliasForTwoDifferentBoschId)
{
	// Boost value for ldmp_llin and anmwtf
	std::istringstream in{
		"0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
		"0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp|mrmCLV|boost-value\n"
		"0x000B; ldmP_Llin; xcdCARBD; Boost / intake manifold pressure - actual value; boost-value\n"
		"0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n"
		"0x000D; fgmFGAKT; xcdCARBV; Current vehicle speed - actual value; vehicle-speed\n"

	};

	EXPECT_ANY_THROW(MeasurementCatalog c{ in });

}