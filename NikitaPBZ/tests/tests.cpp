#include "../src/dboperations.h"
#include <gtest/gtest.h>

TEST(DBoperationsClass, ADD) {
    DBOperations db(":memory:");
    DBData data;
    try {
        std::string testBaggage = "0000000001";
        db.AddToDB(testBaggage, "SU-100", "Иванов И.И.", 15, "Перевес");
        data = db.ReadFormDB(testBaggage);
        
        ASSERT_EQ(data.baggage, testBaggage);
        ASSERT_EQ(data.flight, "SU-100");
        ASSERT_EQ(data.passenger, "Иванов И.И.");
        ASSERT_EQ(data.weight, 15);
        ASSERT_EQ(data.reason, "Перевес");
    }
    catch (std::string &msg) {
        FAIL() << msg;
    }
}

TEST(DBoperationsClass, Delete) {
    DBOperations db(":memory:");
    DBData data;
    try {
        std::string testBaggage = "0000000002";
        db.AddToDB(testBaggage, "SU-101", "Петров П.П.", 20, "Повреждение");
        db.DelFromDB(testBaggage);
        data = db.ReadFormDB(testBaggage);
        
        ASSERT_NE(data.baggage, testBaggage);
    }
    catch (std::string &msg) {
        FAIL() << msg;
    }
}

TEST(DBoperationsClass, Update) {
    DBOperations db(":memory:");
    DBData data;
    try {
        std::string testBaggage = "0000000003";
        std::string newFlight = "SU-202";
        std::string newPassenger = "Сидоров С.С.";
        int newWeight = 0;
        std::string newReason = "Утерян";

        db.AddToDB(testBaggage, "SU-100", "Иванов И.И.", 10, "Перевес");
        db.UpdateInDB(testBaggage, newFlight, newPassenger, newWeight, newReason);
        data = db.ReadFormDB(testBaggage);
        
        ASSERT_EQ(data.flight, newFlight);
        ASSERT_EQ(data.passenger, newPassenger);
        ASSERT_EQ(data.weight, newWeight);
        ASSERT_EQ(data.reason, newReason);
    }
    catch (std::string &msg) {
        FAIL() << msg;
    }
}
