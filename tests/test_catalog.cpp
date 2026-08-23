#include "EDC15/MeasurementCatalog.h"

#include <sstream>
#include <gtest/gtest.h>

namespace {

    // Un catalogue minimal réutilisé par plusieurs tests.
    constexpr const char* kBaseCatalog =
        "0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
        "0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp\n"
        "0x000B; ldmP_Llin; xcdCARBD; Boost / intake manifold pressure - actual value; boost-value\n"
        "0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n"
        "0x000D; fgmFGAKT; xcdCARBV; Current vehicle speed - actual value; vehicle-speed\n";

} // namespace


// ---------------------------------------------------------------------------
// Résolution : ce que le catalogue doit RÉELLEMENT contenir après parsing.
// Les tests EXPECT_NO_THROW ne prouvent pas que quoi que ce soit a été chargé.
// ---------------------------------------------------------------------------

TEST(CatalogTest, ParsesExpectedNumberOfEntries)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    EXPECT_EQ(c.getCatalog().size(), 5u);
}

TEST(CatalogTest, BoschNameAndAliasesResolveToSameMeasurement)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    const auto& byBosch = c.getFromName("dzmNmit");
    const auto& byAlias1 = c.getFromName("rpm");
    const auto& byAlias2 = c.getFromName("engine-speed");

    EXPECT_EQ(&byBosch, &byAlias1);
    EXPECT_EQ(&byBosch, &byAlias2);
}

TEST(CatalogTest, DifferentNamesResolveToDifferentMeasurements)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    EXPECT_NE(&c.getFromName("rpm"), &c.getFromName("coolant-temp"));
}

TEST(CatalogTest, ParsesFieldsCorrectly)
{
    std::istringstream in{ "0x000C; dzmNmit; xcdCARBN; Engine speed; rpm | engine-speed\n" };
    MeasurementCatalog c{ in };

    const auto& m = c.getFromName("rpm");

    EXPECT_EQ(m.boschName, "dzmNmit");
    EXPECT_EQ(m.description, "Engine speed");
    EXPECT_EQ(m.aliases.size(), 2u);
}


// ---------------------------------------------------------------------------
// Casse : la résolution est normalisée, les exemples du README utilisent
// « dzmnmit » alors que le catalogue déclare « dzmNmit ».
// ---------------------------------------------------------------------------

TEST(CatalogTest, LookupIsCaseInsensitiveForBoschName)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    const auto& ref = c.getFromName("dzmNmit");

    EXPECT_EQ(&c.getFromName("dzmnmit"), &ref);
    EXPECT_EQ(&c.getFromName("DZMNMIT"), &ref);
    EXPECT_EQ(&c.getFromName("DzMnMiT"), &ref);
}

TEST(CatalogTest, LookupIsCaseInsensitiveForAlias)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    const auto& ref = c.getFromName("coolant-temp");

    EXPECT_EQ(&c.getFromName("COOLANT-TEMP"), &ref);
    EXPECT_EQ(&c.getFromName("Coolant-Temp"), &ref);
}

TEST(CatalogTest, AliasConflictIsDetectedRegardlessOfCase)
{
    // « BOOST-VALUE » et « boost-value » doivent entrer en conflit.
    std::istringstream in{
        "0x0005; anmWTF; xcdCARBT; Coolant temperature; BOOST-VALUE\n"
        "0x000B; ldmP_Llin; xcdCARBD; Boost pressure; boost-value\n"
    };

    EXPECT_ANY_THROW((MeasurementCatalog{ in }));
}


// ---------------------------------------------------------------------------
// Espaces : « rpm | engine-speed » et « coolant-temp|mrmCLV » coexistent
// dans le fichier livré — le trim doit gérer les deux.
// ---------------------------------------------------------------------------

TEST(CatalogTest, HandlesSpacesAroundAliasSeparator)
{
    std::istringstream in{
        "0x000C; dzmNmit; xcdCARBN; Engine speed; rpm|engine-speed\n"
        "0x000D; fgmFGAKT; xcdCARBV; Vehicle speed; speed   |   vitesse\n"
    };
    MeasurementCatalog c{ in };

    EXPECT_EQ(&c.getFromName("rpm"), &c.getFromName("engine-speed"));
    EXPECT_EQ(&c.getFromName("speed"), &c.getFromName("vitesse"));
}

TEST(CatalogTest, HandlesSpacesAroundFieldSeparator)
{
    std::istringstream in{
        "0x000C;dzmNmit;xcdCARBN;Engine speed;rpm\n"
        "0x000D  ;  fgmFGAKT  ;  xcdCARBV  ;  Vehicle speed  ;  vehicle-speed\n"
    };
    MeasurementCatalog c{ in };

    EXPECT_EQ(c.getCatalog().size(), 2u);
    EXPECT_EQ(c.getFromName("vehicle-speed").boschName, "fgmFGAKT");
}


// ---------------------------------------------------------------------------
// Lookup d'un nom inconnu : le chemin qu'un utilisateur emprunte dès
// la première faute de frappe en ligne de commande.
// ---------------------------------------------------------------------------

TEST(CatalogTest, UnknownNameThrows)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    EXPECT_ANY_THROW(c.getFromName("nexistepas"));
}

TEST(CatalogTest, EmptyNameThrows)
{
    std::istringstream in{ kBaseCatalog };
    MeasurementCatalog c{ in };

    EXPECT_ANY_THROW(c.getFromName(""));
}


// ---------------------------------------------------------------------------
// Entrées dégénérées : message_numbers.txt est éditable à la main,
// documenté comme tel dans le README.
// ---------------------------------------------------------------------------

TEST(CatalogTest, EmptyStreamGivesEmptyCatalog)
{
    std::istringstream in{ "" };
    MeasurementCatalog c{ in };

    EXPECT_EQ(c.getCatalog().size(), 0u);
}

TEST(CatalogTest, MeasurementWithoutAliasIsAccepted)
{
    std::istringstream in{ "0x0004; mrmCLV; xcdCARBM; Calculated engine load\n" };
    MeasurementCatalog c{ in };

    EXPECT_EQ(&c.getFromName("mrmCLV"), &c.getCatalog().front());
    EXPECT_TRUE(c.getFromName("mrmCLV").aliases.empty());
}

TEST(CatalogTest, LastLineWithoutNewlineIsParsed)
{
    // Un utilisateur qui édite le fichier peut très bien enlever le \n final.
    std::istringstream in{ "0x0004; mrmCLV; xcdCARBM; Calculated engine load" };
    MeasurementCatalog c{ in };

    EXPECT_EQ(c.getCatalog().size(), 1u);
}

TEST(CatalogTest, CarriageReturnsAreStripped)
{
    // Fichier édité sous Windows puis lu sous Linux : \r\n.
    // Sans strip, l'alias devient "rpm\r" et le lookup échoue.
    std::istringstream in{ "0x000C; dzmNmit; xcdCARBN; Engine speed; rpm\r\n" };
    MeasurementCatalog c{ in };

    EXPECT_EQ(&c.getFromName("rpm"), &c.getFromName("dzmNmit"));
}


// ---------------------------------------------------------------------------
// Lignes malformées.
//
// ATTENTION : ces quatre tests encodent une DÉCISION DE CONCEPTION que
// tu dois trancher — tolérer et ignorer, ou rejeter ? J'ai écrit la
// version stricte (rejet). Inverse les assertions si tu préfères la
// tolérance ; l'important est que le comportement soit choisi et figé,
// pas subi.
// ---------------------------------------------------------------------------

TEST(CatalogTest, MissingFieldsThrow)
{
    std::istringstream in{ "0x0004; mrmCLV\n" };

    EXPECT_ANY_THROW((MeasurementCatalog{ in }));
}

TEST(CatalogTest, InvalidHexNumberThrows)
{
    std::istringstream in{ "0xZZZZ; mrmCLV; xcdCARBM; Calculated engine load\n" };

    EXPECT_ANY_THROW((MeasurementCatalog{ in }));
}

TEST(CatalogTest, DuplicateMeasurementNumberThrows)
{
    // Même numéro de mesure, deux noms Bosch différents.
    std::istringstream in{
        "0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
        "0x0004; anmWTF; xcdCARBT; Coolant temperature\n"
    };

    EXPECT_ANY_THROW((MeasurementCatalog{ in }));
}

TEST(CatalogTest, BlankLinesAreIgnored)
{
    std::istringstream in{
        "0x0004; mrmCLV; xcdCARBM; Calculated engine load\n"
        "\n"
        "   \n"
        "0x0005; anmWTF; xcdCARBT; Coolant temperature; coolant-temp\n"
    };
    MeasurementCatalog c{ in };

    EXPECT_EQ(c.getCatalog().size(), 2u);
}

TEST(CatalogTest, AliasCannotBeEmpty)
{
    // « rpm || engine-speed » — le champ vide au milieu.
    std::istringstream in{ "0x000C; dzmNmit; xcdCARBN; Engine speed; rpm||engine-speed\n" };

    EXPECT_ANY_THROW((MeasurementCatalog{ in }));
}