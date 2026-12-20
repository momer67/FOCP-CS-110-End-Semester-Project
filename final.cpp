unsigned int combineHashes(unsigned int a, unsigned int b) {
    char x[HASH_HEX_LEN], y[HASH_HEX_LEN], joined[20];
    hashToHex(a, x);
    hashToHex(b, y);
    strcpy(joined, x);
    strcat(joined, y);
    return rudelleHash(joined, 0);
}

unsigned int computeMerkleRoot(unsigned int hashes[], int count) {
    if (count <= 0) {
        return rudelleHash("EMPTY", 0);
    }
    if (count > MAX_BLOCK_TX) {
        return 0;
    }
    unsigned int level[MAX_BLOCK_TX + 1];
    for (int i = 0;i < count;i++) {
        level[i] = hashes[i];
    }
    int n = count;
    while (n > 1) { //keeps pairing hashes until only the root is left
        if (n % 2 != 0) {
            level[n] = level[n - 1]; //an odd leaf is paired with a copy of itself
            n++;
        }
        int nextN = 0;
        for (int i = 0;i < n;i += 2) {
            level[nextN++] = combineHashes(level[i], level[i + 1]);
        }
        n = nextN;
    }
    return level[0];
}

void applyTransaction(int t, int validatorIndex) {
    if (t < 0 || t >= txCount || validatorIndex < 0 || validatorIndex >= walletCount) {
        return;
    }
    if (txStatus[t] != STATUS_PENDING) {
        return;
    }
    int s = txSender[t], r = txReceiver[t];
    if (s != -1) { //moves the fee to the validator and takes the units from the sender
        walletBalance[s] -= txUnits[t];
        walletCredits[s] -= txFee[t];
        walletCredits[validatorIndex] += txFee[t];
        totalFeesCollected += txFee[t];
    }
    walletBalance[r] += txUnits[t];
    txStatus[t] = STATUS_CONFIRMED;
}

bool isApprovedValidator(int w) {
    return (w >= 0 && w < walletCount && walletIsValidator[w] == 1);
}

void buildBlockText(const Block* b, char out[]) {
    char num[24], hex[HASH_HEX_LEN], txH[HASH_HEX_LEN];
    out[0] = '\0';
    intoText(b->index, num);
    strcat(out, num);
    strcat(out, "|");
    intoText(b->timestamp, num);
    strcat(out, num);
    strcat(out, "|");
    hashToHex(b->previousHash, hex);
    strcat(out, hex);
    strcat(out, "|");
    hashToHex(b->merkleRoot, hex);
    strcat(out, hex);
    strcat(out, "|");
    intoText(b->validatorIndex, num);
    strcat(out, num);
    strcat(out, "|");
    if (b->index == 0) { //only the genesis block carries the team details
        strcat(out, CHAIN_TEAM_NAME);
        strcat(out, "|");
        strcat(out, CHAIN_MEMBERS);
        strcat(out, "|");
        strcat(out, GENESIS_MESSAGE);
        strcat(out, "|");
    }
    for (int i = 0;i < b->transactionCount;i++) {
        hashToHex(hashTransaction(b->transactions[i]), txH);
        strcat(out, txH);
        strcat(out, "|");
    }
}

unsigned int computeBlockHash(const Block* b) {
    char buf[BLOCK_TEXT_LEN];
    buildBlockText(b, buf);
    return rudelleHash(buf, 0);
}

void sealBlock(Block* b) {
    if (b == nullptr) {
        return;
    }
    b->blockHash = computeBlockHash(b);
    totalBlocksSealed++;
    char fHex[HASH_HEX_LEN];
    hashToHex(b->blockHash, fHex);
    cout << CLR_GREEN << "   [sealed] Block #" << b->index << " | hash=" << fHex << CLR_RESET << endl;
}

void createGenesisBlock() {
    if (genesisBlock != nullptr) {
        return;
    }
    Block* gen = new Block;
    gen->index = 0;
    gen->timestamp = currentTick;
    gen->previousHash = 0;
    gen->merkleRoot = rudelleHash("EMPTY", 0);
    gen->validationHash = 0;
    gen->validatorIndex = -1;
    gen->transactionCount = 0;
    gen->next = nullptr;
    sealBlock(gen);
    genesisBlock = latestBlock = gen;
    chainLength = 1;
    printBanner(true, "Genesis Block #0 created and linked.");
}

void tamperDemo(int mode, int targetIdx) {
    Block* target = genesisBlock;
    while (target != nullptr && target->index != targetIdx) {
        target = target->next;
    }
    if (target == nullptr || target->index == 0) {
        printBanner(false, "Pick an existing block index >= 1.");
        return;
    }
    if (!verifyChain(false)) {
        return;
    }

    int fTx = (target->transactionCount > 0) ? target->transactions[0] : -1;
    int sUnits = (fTx >= 0) ? txUnits[fTx] : 0, sVal = target->validatorIndex;
    unsigned int sMerkle = target->merkleRoot, sHash = target->blockHash, sVHash = target->validationHash; //saves the real values so they can be restored later

    cout << CLR_RED << "\n[Attack] Tamper Mode " << mode << " on Block #" << target->index << CLR_RESET << endl;
    if (mode == 1 && fTx >= 0) {
        txUnits[fTx] += 1; //changes units without fixing any hashes
    }
    else if (mode == 2) {
        target->blockHash += 1; //corrupts the stored hash directly
    }
    else if (mode == 3) {
        for (int i = 0;i < walletCount;i++) { //swaps in a validator that is not approved
            if (!isApprovedValidator(i)) {
                target->validatorIndex = i;
                target->validationHash = makeValidationHash(target->blockHash, rudelleHash(walletName[i], 0));
                break;
            }
        }
    }
    else if (mode == 4 && fTx >= 0) {
        txUnits[fTx] += 3; //fixes the merkle root and hash but forgets the validationHash
        unsigned int leaves[MAX_BLOCK_TX];
        for (int i = 0;i < target->transactionCount;i++) {
            leaves[i] = hashTransaction(target->transactions[i]);
        }
        target->merkleRoot = computeMerkleRoot(leaves, target->transactionCount);
        target->blockHash = computeBlockHash(target);
    }
    else {
        printBanner(false, "Use mode 1..4 on a non-empty block.");
        return;
    }

    bool caught = !verifyChain(false);
    if (fTx >= 0) { //puts everything back the way it was
        txUnits[fTx] = sUnits;
    }
    target->merkleRoot = sMerkle;
    target->blockHash = sHash;
    target->validatorIndex = sVal;
    target->validationHash = sVHash;
    bool restored = verifyChain(false);
    if (caught && restored) {
        printBanner(true, "Tamper caught and chain restored.");
    }
}

void printWallets() {
    cout << CLR_GREEN << "\n=== WALLETS ===" << CLR_RESET << endl;
    for (int i = 0;i < walletCount;i++) {
        cout << "  [" << i << "] " << walletName[i] << " | units=" << walletBalance[i] << " | credits=" << walletCredits[i] << " | " << (isApprovedValidator(i) ? "VALIDATOR" : "Node") << endl;
    }
}

void printHistoryByProduct(const char product[]) {
    cout << CLR_MAGENTA << "\n=== JOURNEY: " << product << " ===" << CLR_RESET << endl;
    int found = 0;
    for (Block* c = genesisBlock;c != nullptr;c = c->next) { //looks through every block except genesis for the product
        if (c->index > 0) {
            for (int i = 0;i < c->transactionCount;i++) {
                int t = c->transactions[i];
                if (strcmp(txProduct[t], product) == 0) {
                    cout << "  Block #" << c->index << " | " << txEvent[t] << " | " << (txSender[t] == -1 ? "SYSTEM" : walletName[txSender[t]]) << " -> " << walletName[txReceiver[t]] << " (" << txUnits[t] << " units)" << endl;
                    found++;
                }
            }
        }
    }
    if (!found) {
        cout << CLR_DIM << "No records for " << product << CLR_RESET << endl;
    }
}

void printAllHistory() {
    cout << CLR_CYAN << "\n=== TRANSACTIONS ===" << CLR_RESET << endl;
    for (int i = 0;i < txCount;i++) {
        cout << "  TX#" << i << " " << txEvent[i] << " " << txProduct[i] << " | " << (txSender[i] == -1 ? "SYSTEM" : walletName[txSender[i]]) << " -> " << walletName[txReceiver[i]] << " | u=" << txUnits[i] << " f=" << txFee[i] << " | " << (txStatus[i] == STATUS_CONFIRMED ? "CONFIRMED" : (txStatus[i] == STATUS_PENDING ? "PENDING" : "REJECTED")) << endl;
    }
}

void printStats() {
    int conf = 0, rej = 0, rich = -1;
    for (int i = 0;i < txCount;i++) { //counts confirmed and rejected transactions
        if (txStatus[i] == STATUS_CONFIRMED) {
            conf++;
        }
        else if (txStatus[i] == STATUS_REJECTED) {
            rej++;
        }
    }
    for (int i = 0;i < walletCount;i++) { //finds the wallet holding the most units
        if (rich == -1 || walletBalance[i] > walletBalance[rich]) {
            rich = i;
        }
    }
    cout << CLR_BLUE << "\n=== STATS ===" << CLR_RESET << " blocks=" << chainLength << " sealed=" << totalBlocksSealed << " tx=" << txCount << " (ok=" << conf << " pend=" << mempoolCount << " rej=" << rej << ") fees=" << totalFeesCollected << endl;
    if (rich >= 0) {
        cout << "  Richest: " << walletName[rich] << " (" << walletBalance[rich] << " units)\n";
    }
}

void freeBlockchain() {
    for (Block* c = genesisBlock;c != nullptr;) { //deletes every block one by one
        Block* nxt = c->next;
        delete c;
        c = nxt;
    }
    genesisBlock = latestBlock = nullptr;
    chainLength = 0;
}

void initializeDemoWorld() {
    if (walletCount > 0) {
        return;
    }
    createWallet("Supplier S01", 0);
    createWallet("Factory F01", 0);
    createWallet("Retailer R01", 0);
    createWallet("Validator V01", 1);
    createGenesisBlock();
    int seedTx = createTransaction("SOURCE", "SHIRT01", -1, 0, 100, 0); //starts the supplier with some stock
    if (seedTx >= 0 && txStatus[seedTx] == STATUS_PENDING) {
        addBlock(3);
    }
}

void showMenu() {
    int choice = -1;
    do {
        clearScreen();
        showRudelleShowcase();
        drawDynamicChainMap();
        cout << "\n1.Create Tx  2.Add Block  \n3.Block List  4.Block Details  \n5.Wallets  6.All Tx\n" << "7.Product Journey  8.Verify  \n9.Tamper Demo  10.Stats  \n11.Game  0.Exit\n" << CLR_CYAN << "Choice: " << CLR_RESET;
        cin >> choice;
        if (cin.fail()) { //bad input is cleared and the menu is shown again
            cin.clear();
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            continue;
        }
        switch (choice) {
        case 1: {
            int s, r, u, f;
            char e[EVENT_LEN], p[PRODUCT_LEN];
            printWallets();
            cout << "(Transaction: Event(SOURCE/MAKE/MOVE/SELL)- Sender - Receiver - Product - Units - Fee: ";
            cin >> setw(EVENT_LEN) >> e >> s >> r >> setw(PRODUCT_LEN) >> p >> u >> f;
            int t = createTransaction(e, p, s, r, u, f);
            if (t >= 0 && txStatus[t] == STATUS_PENDING) {
                printBanner(true, "Queued TX#" + to_string(t));
            }
            else {
                printBanner(false, t >= 0 ? txReason[t] : "Ledger full");
            }
            delayTicks(2);
            break;
        }
        case 2: {
            int v;
            cout << "Validator index: ";
            cin >> v;
            addBlock(v);
            delayTicks(2);
            break;
        }
        case 3:
            printBlockList();
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            break;
        case 4: {
            int b;
            cout << "Block index: ";
            cin >> b;
            printBlockDetails(b);
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            break;
        }
        case 5:
            printWallets();
            cout << "\nPress Enter to return to menu...";
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            clearScreen();
            break;
        case 6:
            printAllHistory();
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            break;
        case 7: {
            char p[PRODUCT_LEN];
            cout << "Product ID: ";
            cin >> setw(PRODUCT_LEN) >> p;
            printHistoryByProduct(p);
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            break;
        }
        case 8:
            verifyChain(true);
            cout << "\nPress Enter to return to menu...";
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            clearScreen();
            break;
        case 9: {
            int m, b;
            cout << "Mode(1..4) Block(>=1): ";
            cin >> m >> b;
            tamperDemo(m, b);
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            break;
        }
        case 10:
            printStats();
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            break;
        case 11:
            playSupplyDetectiveGame();
            cout << "\nPress Enter to return to menu...";
            cin.ignore(MAX_INPUT_FLUSH, '\n');
            cin.get();
            clearScreen();
            break;
        case 0:
            printStats();
            freeBlockchain(); //frees the chain memory before the program ends
            cout << CLR_GREEN << "Goodbye!\n" << CLR_RESET;
            break;
        default:
            printBanner(false, "Invalid option.");
            delayTicks(1);

        }
    } while (choice != 0);
}

int main() {
    srand((unsigned int)time(0)); //seeds the random generator once
    clearScreen();
    showRudelleShowcase();
    wiggleStitchMascot(1);
    initializeDemoWorld();
    verifyChain(false);
    delayTicks(1);
    showMenu();
    return 0;
}
