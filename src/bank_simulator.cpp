#include "bank_simulator.h"

CustomerQueue::CustomerQueue() : head(nullptr), tail(nullptr), size(0) {}

CustomerQueue::~CustomerQueue() {
	this->clear();
}

bool CustomerQueue::isEmpty() const {
	return this->size == 0;
}

void CustomerQueue::enqueue(Customer* customer) {
	customer->next = nullptr;
	customer->prev = this->tail;
	if (this->tail) this->tail->next = customer;
	else this->head = customer;
	this->tail = customer;
	this->size++;
}

Customer* CustomerQueue::extract(Customer* customer) {
	if (customer->prev) customer->prev->next = customer->next;
	else this->head = customer->next;
	if (customer->next) customer->next->prev = customer->prev;
	else this->tail = customer->prev;
	customer->prev = nullptr;
	customer->next = nullptr;
	this->size--;
	return customer;
}

Customer* CustomerQueue::dequeue() {
	return this->isEmpty() ? nullptr : this->extract(this->head);
}

Customer* CustomerQueue::findFirstDepositorAfterHead() const {
	for (Customer* customer = this->head ? this->head->next : nullptr; customer; customer = customer->next) {
		if (customer->operation == OperationType::Deposit) return customer;
	}
	return nullptr;
}

void CustomerQueue::clear() {
	Customer* customer;
	while ((customer = this->dequeue()) != nullptr) {
		delete customer;
	}
}

Teller::Teller() :
	index(0), preferential(false), servedSincePreferential(0), exits(0), cash(0),
	deposits(0), withdrawals(0), rejections(0), totalDeposited(0), totalWithdrawn(0) {}

BankSimulator::BankSimulator() :
	regularTurn(0), servedThisRound(0), stalled(false), preferentialTellers(0), vault(BankRules::INITIAL_VAULT),
	nextId(0), generatedCustomers(0), maxCustomers(0), servedCustomers(0), rejectedCustomers(0), round(0), currentTeller(0) {}

int BankSimulator::preferentialTellerCount(int tellerCount) {
	int count = (3 * tellerCount + 9) / 10;
	if (count < 1) count = 1;
	if (count >= tellerCount) count = tellerCount - 1;
	return count;
}

void BankSimulator::begin(int tellerCount, int initialCustomers, int maxCustomers) {
	this->random.seed(std::random_device{}());

	this->tellers = std::vector<Teller>(tellerCount);
	this->preferentialTellers = preferentialTellerCount(tellerCount);
	for (int i = 0; i < tellerCount; ++i) {
		this->tellers[i].index = i;
		this->tellers[i].preferential = i < this->preferentialTellers;
	}
	this->outsidePreferential.clear();
	this->outsideRegular.clear();

	this->vault = BankRules::INITIAL_VAULT;
	this->nextId = 0;
	this->generatedCustomers = 0;
	this->maxCustomers = maxCustomers;
	this->servedCustomers = 0;
	this->rejectedCustomers = 0;
	this->round = 0;
	this->currentTeller = 0;
	this->regularTurn = 0;
	this->servedThisRound = 0;
	this->stalled = false;

	this->generateArrivals(initialCustomers);
}

Customer* BankSimulator::createCustomer() {
	std::uniform_int_distribution<int> percent(0, 99);
	std::uniform_int_distribution<int> coin(0, 1);
	std::uniform_int_distribution<int> hundreds(BankRules::MIN_AMOUNT / 100, BankRules::MAX_AMOUNT / 100);

	Customer* customer = new Customer();
	customer->id = ++this->nextId;
	customer->preferential = percent(this->random) < BankRules::PREFERENTIAL_PROBABILITY;
	customer->operation = coin(this->random) ? OperationType::Withdrawal : OperationType::Deposit;
	customer->amount = hundreds(this->random) * 100.0;
	customer->prev = nullptr;
	customer->next = nullptr;
	this->generatedCustomers++;
	return customer;
}

Teller* BankSimulator::findTellerWithRoom(bool preferential) {
	Teller* best = nullptr;
	for (Teller& teller : this->tellers) {
		if (teller.preferential != preferential || teller.queue.size >= BankRules::MAX_QUEUE_SIZE) continue;
		if (!best || teller.queue.size < best->queue.size) best = &teller;
	}
	return best;
}

void BankSimulator::refillFromOutside() {
	Teller* teller;
	while (!this->outsidePreferential.isEmpty() && (teller = this->findTellerWithRoom(true)) != nullptr) {
		teller->queue.enqueue(this->outsidePreferential.dequeue());
	}
	while (!this->outsideRegular.isEmpty() && (teller = this->findTellerWithRoom(false)) != nullptr) {
		teller->queue.enqueue(this->outsideRegular.dequeue());
	}
}

void BankSimulator::placeCustomer(Customer* customer) {
	CustomerQueue& outside = customer->preferential ? this->outsidePreferential : this->outsideRegular;
	Teller* teller = outside.isEmpty() ? this->findTellerWithRoom(customer->preferential) : nullptr;
	if (teller) teller->queue.enqueue(customer);
	else outside.enqueue(customer);
}

void BankSimulator::generateArrivals(int count) {
	for (int i = 0; i < count && this->generatedCustomers < this->maxCustomers; ++i) {
		this->placeCustomer(this->createCustomer());
	}
}

bool BankSimulator::registerExit(Teller& source) {
	source.exits++;
	this->refillFromOutside();
	if (source.exits % BankRules::EXITS_PER_GROUP != 0) return false;
	this->generateArrivals(BankRules::ARRIVALS_PER_GROUP);
	return true;
}

Teller* BankSimulator::chooseSource(Teller& teller, bool& tookFromPreferential, bool& tookFromRegular) {
	tookFromPreferential = false;
	tookFromRegular = false;

	if (!teller.preferential && teller.servedSincePreferential >= BankRules::REGULAR_TURNS_PER_PREFERENTIAL) {
		Teller* longest = nullptr;
		for (Teller& candidate : this->tellers) {
			if (candidate.preferential && !candidate.queue.isEmpty() &&
				(!longest || candidate.queue.size > longest->queue.size)) {
				longest = &candidate;
			}
		}
		if (longest) {
			tookFromPreferential = true;
			return longest;
		}
	}

	if (!teller.queue.isEmpty()) return &teller;

	if (teller.preferential) {
		int regularCount = (int)this->tellers.size() - this->preferentialTellers;
		for (int k = 0; k < regularCount; ++k) {
			int index = this->preferentialTellers + (this->regularTurn + k) % regularCount;
			if (!this->tellers[index].queue.isEmpty()) {
				this->regularTurn = (this->regularTurn + k + 1) % regularCount;
				tookFromRegular = true;
				return &this->tellers[index];
			}
		}
	}
	return nullptr;
}

void BankSimulator::processOperation(Teller& teller, Customer* customer) {
	if (customer->operation == OperationType::Deposit) {
		teller.cash += customer->amount;
		teller.deposits++;
		teller.totalDeposited += customer->amount;
		return;
	}

	if (teller.cash >= customer->amount) {
		teller.cash -= customer->amount;
	}
	else {
		this->vault -= customer->amount - teller.cash;
		teller.cash = 0;
	}
	teller.withdrawals++;
	teller.totalWithdrawn += customer->amount;
}

TurnResult BankSimulator::serve(Teller& teller) {
	TurnResult result = {};
	result.outcome = TurnOutcome::Idle;
	result.tellerIndex = teller.index;
	result.sourceTellerIndex = -1;
	result.postponedCustomerId = -1;

	bool tookFromPreferential;
	bool tookFromRegular;
	Teller* source = this->chooseSource(teller, tookFromPreferential, tookFromRegular);
	if (!source) return result;

	result.sourceTellerIndex = source->index;
	result.tookFromPreferential = tookFromPreferential;
	result.tookFromRegular = tookFromRegular;

	Customer* customer = source->queue.head;
	double available = teller.cash + this->vault;

	if (customer->operation == OperationType::Withdrawal && customer->amount > available) {
		Customer* depositor = source->queue.findFirstDepositorAfterHead();
		if (depositor) {
			result.postponedCustomerId = customer->id;
			customer = source->queue.extract(depositor);
		}
		else {
			customer = source->queue.extract(customer);
			teller.rejections++;
			this->rejectedCustomers++;
			result.outcome = TurnOutcome::Rejected;
			result.customerId = customer->id;
			result.customerPreferential = customer->preferential;
			result.operation = customer->operation;
			result.amount = customer->amount;
			delete customer;
			result.arrivalsTriggered = this->registerExit(*source);
			return result;
		}
	}
	else {
		customer = source->queue.extract(customer);
	}

	this->processOperation(teller, customer);
	this->servedCustomers++;

	if (!teller.preferential) {
		if (tookFromPreferential) teller.servedSincePreferential = 0;
		else teller.servedSincePreferential++;
	}

	result.outcome = TurnOutcome::Served;
	result.customerId = customer->id;
	result.customerPreferential = customer->preferential;
	result.operation = customer->operation;
	result.amount = customer->amount;
	delete customer;
	result.arrivalsTriggered = this->registerExit(*source);
	return result;
}

TurnResult BankSimulator::step() {
	if (this->isFinished()) {
		TurnResult idle = {};
		idle.outcome = TurnOutcome::Idle;
		idle.tellerIndex = -1;
		idle.sourceTellerIndex = -1;
		idle.postponedCustomerId = -1;
		return idle;
	}

	if (this->currentTeller == 0) {
		this->round++;
		this->servedThisRound = 0;
	}

	TurnResult result = this->serve(this->tellers[this->currentTeller]);
	if (result.outcome != TurnOutcome::Idle) this->servedThisRound++;
	if (!this->hasPeople() && this->generatedCustomers < this->maxCustomers) {
		this->generateArrivals(BankRules::ARRIVALS_PER_GROUP);
		result.arrivalsTriggered = true;
	}

	this->currentTeller++;
	if (this->currentTeller >= (int)this->tellers.size()) {
		this->currentTeller = 0;
		this->refillFromOutside();
		if (this->servedThisRound == 0 && this->hasPeople()) this->stalled = true;
	}
	return result;
}

bool BankSimulator::hasPeople() const {
	if (!this->outsidePreferential.isEmpty() || !this->outsideRegular.isEmpty()) return true;
	for (const Teller& teller : this->tellers) {
		if (!teller.queue.isEmpty()) return true;
	}
	return false;
}

bool BankSimulator::isFinished() const {
	return this->tellers.empty() || this->stalled || !this->hasPeople();
}

double BankSimulator::totalCash() const {
	double total = 0;
	for (const Teller& teller : this->tellers) total += teller.cash;
	return total;
}

double BankSimulator::totalDeposited() const {
	double total = 0;
	for (const Teller& teller : this->tellers) total += teller.totalDeposited;
	return total;
}

double BankSimulator::totalWithdrawn() const {
	double total = 0;
	for (const Teller& teller : this->tellers) total += teller.totalWithdrawn;
	return total;
}
