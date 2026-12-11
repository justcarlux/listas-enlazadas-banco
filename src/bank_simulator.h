#pragma once
#include <vector>
#include <random>

namespace BankRules {
	constexpr const int MAX_QUEUE_SIZE = 25;
	constexpr const int EXITS_PER_GROUP = 2;
	constexpr const int ARRIVALS_PER_GROUP = 8;
	constexpr const int REGULAR_TURNS_PER_PREFERENTIAL = 3;
	constexpr const double INITIAL_VAULT = 100000.0;
	constexpr const int PREFERENTIAL_PROBABILITY = 25;
	constexpr const int MIN_AMOUNT = 100;
	constexpr const int MAX_AMOUNT = 20000;
}

enum class OperationType {
	Deposit,
	Withdrawal
};

struct Customer {
	int id;
	bool preferential;
	OperationType operation;
	double amount;
	Customer* prev;
	Customer* next;
};

class CustomerQueue {
public:
	Customer* head;
	Customer* tail;
	int size;
	CustomerQueue();
	CustomerQueue(const CustomerQueue&) = delete;
	CustomerQueue& operator=(const CustomerQueue&) = delete;
	~CustomerQueue();
	bool isEmpty() const;
	void enqueue(Customer* customer);
	Customer* dequeue();
	Customer* extract(Customer* customer);
	Customer* findFirstDepositorAfterHead() const;
	void clear();
};

struct Teller {
	int index;
	bool preferential;
	CustomerQueue queue;
	int servedSincePreferential;
	int exits;
	double cash;
	int deposits;
	int withdrawals;
	int rejections;
	double totalDeposited;
	double totalWithdrawn;
	Teller();
};

enum class TurnOutcome {
	Idle,
	Served,
	Rejected
};

struct TurnResult {
	TurnOutcome outcome;
	int tellerIndex;
	int sourceTellerIndex;
	int customerId;
	bool customerPreferential;
	OperationType operation;
	double amount;
	bool tookFromPreferential;
	bool tookFromRegular;
	int postponedCustomerId;
	bool arrivalsTriggered;
};

class BankSimulator {
private:
	std::mt19937 random;
	int regularTurn;
	int servedThisRound;
	bool stalled;
	Customer* createCustomer();
	Teller* findTellerWithRoom(bool preferential);
	void refillFromOutside();
	void placeCustomer(Customer* customer);
	void generateArrivals(int count);
	bool registerExit(Teller& source);
	Teller* chooseSource(Teller& teller, bool& tookFromPreferential, bool& tookFromRegular);
	void processOperation(Teller& teller, Customer* customer);
	TurnResult serve(Teller& teller);
public:
	std::vector<Teller> tellers;
	int preferentialTellers;
	CustomerQueue outsidePreferential;
	CustomerQueue outsideRegular;
	double vault;
	int nextId;
	int generatedCustomers;
	int maxCustomers;
	int servedCustomers;
	int rejectedCustomers;
	int round;
	int currentTeller;
	BankSimulator();
	static int preferentialTellerCount(int tellerCount);
	void begin(int tellerCount, int initialCustomers, int maxCustomers);
	TurnResult step();
	bool hasPeople() const;
	bool isFinished() const;
	double totalCash() const;
	double totalDeposited() const;
	double totalWithdrawn() const;
};
