#include <iostream>
#include <cstring>
#include <cstdlib>
#include <iomanip>
#include <ctime>
using namespace std;

const string CLR_RESET = "\033[0m";//ansi codes that colour the terminal text
const string CLR_BOLD="\033[1m";
const string CLR_RED = "\033[38;5;196m";
const string CLR_GREEN="\033[38;5;46m";
const string CLR_BLUE = "\033[38;5;33m";
const string CLR_YELLOW="\033[38;5;226m";
const string CLR_CYAN = "\033[38;5;51m";
const string CLR_MAGENTA="\033[38;5;205m";
const string CLR_GOLD = "\033[38;5;214m";
const string CLR_DIM="\033[38;5;245m";
const int WIGGLE_FRAMES = 4;
const int SPIN_SPIN_COUNT=220000;
const int MAX_INPUT_FLUSH = 10000;
const unsigned int TEAM_SEED=54; //seed built from the team ids
const unsigned long long MOD31 = 2147483648ULL;
const unsigned long long MOD32=4294967296ULL;
const int MAX_WALLETS = 20;
const int NAME_LEN=20;
const int INITIAL_CREDITS = 100;
const int RSA_START_E=17;
const int SEED_HASH_MOD = 1000;
char walletName[MAX_WALLETS][NAME_LEN];
int walletE[MAX_WALLETS], walletN[MAX_WALLETS], walletD[MAX_WALLETS];
int walletBalance[MAX_WALLETS];
int walletIsValidator[MAX_WALLETS];
int walletCredits[MAX_WALLETS];
int walletCount = 0;
const int MAX_TX=200;
const int MAX_MEMPOOL = 20;
const int MAX_BLOCK_TX=8;
const int EVENT_LEN = 8;
const int PRODUCT_LEN=12;
const int REASON_LEN = 40;
const int TX_TEXT_LEN=180;

const int STATUS_PENDING = 0;
const int STATUS_CONFIRMED=1;
const int STATUS_REJECTED = 2;
char txEvent[MAX_TX][EVENT_LEN], txProduct[MAX_TX][PRODUCT_LEN];
char txReason[MAX_TX][REASON_LEN];
int txSender[MAX_TX], txReceiver[MAX_TX];
int txUnits[MAX_TX], txFee[MAX_TX], txTick[MAX_TX];
int txSignature[MAX_TX], txStatus[MAX_TX];
int txCount = 0, currentTick = 0, totalFeesCollected = 0;
int mempool[MAX_MEMPOOL], mempoolCount = 0;
const int DEFAULT_REWARD=10;
const int BLOCK_TEXT_LEN = 320;
const int HASH_HEX_LEN=9;
struct Block{
    int index, timestamp, validatorIndex, transactionCount;
    unsigned int previousHash, merkleRoot, blockHash, validationHash;
    int transactions[MAX_BLOCK_TX];
    Block*next;
};
Block*genesisBlock=nullptr;
Block*latestBlock = nullptr;
int chainLength=0;
int miningReward = DEFAULT_REWARD, totalBlocksSealed=0;
const char CHAIN_TEAM_NAME[]="RDO Productions";
const char CHAIN_MEMBERS[] = "Rufia Saqib, Diya Babar, Omer Khan";
const char GENESIS_MESSAGE[]="Every thread has a story. Every block preserves it.";

//rufia saqib
unsigned int xor32(unsigned int a, unsigned int b);//xor operation but for 32 bits
unsigned int rotl32(unsigned int value, int shift);//rotl32 aka the rotation one for 32 bits
unsigned int rudelleHash(const char text[], unsigned int prevHash); //char text same logic
void hashToHex(unsigned int hash, char out[]); //7 idgit hex
unsigned int makeValidationHash(unsigned int blockHash, unsigned int validatorHash);//
int gcd(int a, int b);
long long modPow(long long base, long long exp, long long mod);
void generateKeyPair(int seed, int& e, int& d, int& n);
int signText(const char text[], int d, int n);
bool verifySignature(const char text[], int signature, int e, int n);
int findWallet(const char name[]);//strcmp to check if it exists
int createWallet(const char name[], int isValidator);
void printBlockList();
void printBlockDetails(int blockIndex);
void sortMempoolByFee();
int takeTopTransactions(int maxCount, int chosen[]);

//omer khan
void intoText(int number, char output[]);
void buildTxText(int transactionIndex, char transactionText[]);
int pendingUnitsFrom(int walletIndex);
bool validateTransaction(const char eventType[], int sender, int receiver, int units, int fee, char reason[]);
bool addToMempool(int transactionIndex);
int createTransaction(const char eventType[], const char productID[], int sender, int receiver, int units, int fee);
bool addBlock(int validatorIndex);
bool verifyChain(bool verboseTrace);
unsigned int hashTransaction(int transactionIndex);
void clearScreen();
void delayTicks(int steps);
void printBanner(bool success, const string& msg);
void showRudelleShowcase();
void wiggleStitchMascot(int cycles);
void drawDynamicChainMap();
void playSupplyDetectiveGame();


//diya babar
void applyTransaction(int transactionIndex, int validatorIndex);
bool isApprovedValidator(int walletIndex); //checks if the walletCount index is valid aka walletisApprovedValidator[w]==1
void buildBlockText(const Block*block, char out[]);
unsigned int computeBlockHash(const Block*block);
unsigned int combineHashes(unsigned int firstHash, unsigned int secondHash);
unsigned int computeMerkleRoot(unsigned int hashes[], int count);
void sealBlock(Block*block);
void createGenesisBlock();
void tamperDemo(int mode, int targetBlockIndex);
void printWallets();
void printHistoryByProduct(const char product[]);
void printAllHistory();
void printStats();
void freeBlockchain();
void initializeDemoWorld();
void showMenu();

void intoText(int number, char output[]){
    char rev[16];
    int count = 0, pos = 0;
    bool isNeg=(number<0);
    if(isNeg){
        number = -number;
    }
    if(number==0){
        rev[count++]='0';
    }
    while(number>0){ //collects the digits in reverse order
        rev[count++] = (char)('0' + (number % 10));
        number/=10;
    }
    if(isNeg){
        output[pos++] = '-';
    }
    for(int i=count-1;i>=0;i--){
        output[pos++]=rev[i];
    }
    output[pos] = '\0';
}

void buildTxText(int t, char out[]){
    char sBuf[NAME_LEN], rBuf[NAME_LEN], uBuf[16], fBuf[16], tkBuf[16];
    strcpy(sBuf, (txSender[t]==-1) ? "SYSTEM" : (txSender[t]>=0&&txSender[t]<walletCount ? walletName[txSender[t]] : "INVALID"));
    strcpy(rBuf, (txReceiver[t]>=0&&txReceiver[t]<walletCount) ? walletName[txReceiver[t]] : "INVALID");
    intoText(txUnits[t], uBuf);
    intoText(txFee[t], fBuf);
    intoText(txTick[t], tkBuf);
    strcpy(out, txEvent[t]); //joins every field into one text separated by bars
    strcat(out, "|");
    strcat(out, txProduct[t]);
    strcat(out, "|");
    strcat(out, sBuf);
    strcat(out, "|");
    strcat(out, rBuf);
    strcat(out, "|");
    strcat(out, uBuf);
    strcat(out, "|");
    strcat(out, fBuf);
    strcat(out, "|");
    strcat(out, tkBuf);
}

int pendingUnitsFrom(int walletIndex){
    int reserved = 0;
    for(int i=0;i<mempoolCount;i++){ //adds up units already promised by this wallet in the mempool
        int txIdx=mempool[i];
        if(txIdx>=0&&txIdx<txCount&&txSender[txIdx]==walletIndex){
            reserved += txUnits[txIdx];
        }
    }
    return reserved;
}

bool validateTransaction(const char eventType[], int sender, int receiver, int units, int fee, char reason[]){
    if((strcmp(eventType, "SOURCE")!=0)&&(strcmp(eventType, "MAKE")!=0)&&(strcmp(eventType, "MOVE")!=0)&&(strcmp(eventType, "SELL")!=0)){
        strcpy(reason, "Unknown event type");
        return false;
    }
    if(receiver<0||receiver>=walletCount){
        strcpy(reason, "Receiver does not exist");
        return false;
    }
    if(strcmp(eventType, "SOURCE")==0){
        if(sender!=-1){
            strcpy(reason, "SOURCE must come from SYSTEM");
            return false;
        }
    }else if(sender<0||sender>=walletCount){
        strcpy(reason, "Sender does not exist");
        return false;
    }
    if(units<=0){
        strcpy(reason, "Units must be positive");
        return false;
    }
    if(fee<0){
        strcpy(reason, "Fee cannot be negative");
        return false;
    }
    if(sender==receiver){
        strcpy(reason, "Sender and receiver are the same");
        return false;
    }
    if(sender!=-1){ //normal senders need enough units and credits
        if(walletBalance[sender] - pendingUnitsFrom(sender)<units){
            strcpy(reason, "Not enough units including pending");
            return false;
        }
        if(walletCredits[sender]<fee){
            strcpy(reason, "Not enough credits for fee");
            return false;
        }
    }
    return true;
}

bool addToMempool(int transactionIndex){
    if(mempoolCount>=MAX_MEMPOOL){
        return false;
    }
    mempool[mempoolCount++] = transactionIndex;
    return true;
}

int createTransaction(const char eventType[], const char productID[], int sender, int receiver, int units, int fee){
    if(txCount>=MAX_TX){
        return -1;
    }
    int idx=txCount++;
    if((int)strlen(eventType)>=EVENT_LEN||(int)strlen(productID)>=PRODUCT_LEN){ //text too long to store so it is recorded as rejected
        strcpy(txEvent[idx], "INVALID");
        strcpy(txProduct[idx], "BAD_ID");
        txSender[idx] = sender; txReceiver[idx]=receiver; txUnits[idx] = units; txFee[idx]=fee;
        txTick[idx] = ++currentTick;
        txSignature[idx]=0;
        txStatus[idx] = STATUS_REJECTED;
        strcpy(txReason[idx], "Input text too long");
        return idx;
    }
    strcpy(txEvent[idx], eventType);
    strcpy(txProduct[idx], productID);
    txSender[idx]=sender; txReceiver[idx] = receiver; txUnits[idx]=units; txFee[idx] = fee;
    txTick[idx]=++currentTick;
    txSignature[idx] = 0;
    txReason[idx][0]='\0';
    char reason[REASON_LEN];
    if(validateTransaction(eventType, sender, receiver, units, fee, reason)){
        char canonical[TX_TEXT_LEN];
        buildTxText(idx, canonical);
        if(sender!=-1){ //the sender signs the canonical text of the transaction
            txSignature[idx] = signText(canonical, walletD[sender], walletN[sender]);
        }
        if(addToMempool(idx)){
            txStatus[idx]=STATUS_PENDING;
        }else{
            txStatus[idx] = STATUS_REJECTED;
            strcpy(txReason[idx], "Mempool full");
        }
    }else{
        txStatus[idx]=STATUS_REJECTED;
        strcpy(txReason[idx], reason);
    }
    return idx;
}

unsigned int hashTransaction(int t){
    char canonical[TX_TEXT_LEN], sigBuf[16], full[TX_TEXT_LEN + 24];
    buildTxText(t, canonical);
    intoText(txSignature[t], sigBuf);
    strcpy(full, canonical);
    strcat(full, "|");
    strcat(full, sigBuf);
    return rudelleHash(full, 0);
}

bool addBlock(int validatorIndex){
    if(!isApprovedValidator(validatorIndex)){
        printBanner(false, "Not an approved validator.");
        return false;
    }
    if(genesisBlock==nullptr){
        createGenesisBlock();
    }
    if(genesisBlock==nullptr||txCount>=MAX_TX){
        printBanner(false, "Cannot allocate reward tx.");
        return false;
    }

    sortMempoolByFee();
    int chosen[MAX_BLOCK_TX], chosenCount = 0;
    for(int i=0;i<mempoolCount&&chosenCount<MAX_BLOCK_TX - 1;i++){ //picks the best paying pending transactions and leaves room for the reward
        int t=mempool[i];
        if(t>=0&&t<txCount&&txStatus[t]==STATUS_PENDING){
            chosen[chosenCount++] = t;
        }
    }

    int rTx=txCount++; //the reward transaction pays the validator from the system
    strcpy(txEvent[rTx], "SOURCE");
    strcpy(txProduct[rTx], "REWARD");
    txReason[rTx][0] = '\0';
    txSender[rTx]=-1;
    txReceiver[rTx] = validatorIndex;
    txUnits[rTx]=miningReward;
    txFee[rTx] = 0;
    txTick[rTx]=++currentTick;
    txSignature[rTx] = 0;
    txStatus[rTx]=STATUS_PENDING;

    Block*blk = new Block;
    blk->index=chainLength;
    blk->timestamp = ++currentTick;
    blk->previousHash=latestBlock->blockHash;
    blk->validatorIndex = validatorIndex;
    blk->transactionCount=chosenCount + 1;
    blk->transactions[0] = rTx;
    for(int i=0;i<chosenCount;i++){
        blk->transactions[i + 1]=chosen[i];
    }

    unsigned int leaves[MAX_BLOCK_TX];
    for(int i=0;i<blk->transactionCount;i++){
        leaves[i] = hashTransaction(blk->transactions[i]);
    }
    blk->merkleRoot=computeMerkleRoot(leaves, blk->transactionCount);

    cout<<CLR_YELLOW<<"Creating Block #"<<blk->index<<" ("<<walletName[validatorIndex]<<")..."<<CLR_RESET<<endl;
    sealBlock(blk);
    blk->validationHash=makeValidationHash(blk->blockHash, rudelleHash(walletName[validatorIndex], 0));

    for(int i=0;i<blk->transactionCount;i++){ //every signed transaction must verify before the block is accepted
        int t = blk->transactions[i];
        if(txSender[t]!=-1){
            char txt[TX_TEXT_LEN];
            buildTxText(t, txt);
            if(!verifySignature(txt, txSignature[t], walletE[txSender[t]], walletN[txSender[t]])){
                delete blk;
                txStatus[rTx]=STATUS_REJECTED;
                strcpy(txReason[rTx], "Invalid signature");
                printBanner(false, "Block aborted: invalid signature.");
                return false;
            }
        }
    }

    applyTransaction(rTx, validatorIndex);
    for(int i=0;i<chosenCount;i++){
        applyTransaction(chosen[i], validatorIndex);
    }

    int kept = 0;
    for(int i=0;i<mempoolCount;i++){ //keeps only the transactions that were not put in the block
        bool used=false;
        for(int j=0;j<chosenCount;j++){
            if(mempool[i]==chosen[j]){
                used = true;
            }
        }
        if(!used){
            mempool[kept++]=mempool[i];
        }
    }
    mempoolCount = kept;

    blk->next=nullptr;
    latestBlock->next = blk; //links the new block to the end of the chain
    latestBlock=blk;
    chainLength++;
    wiggleStitchMascot(2);
    printBanner(true, "Block #" + to_string(blk->index) + " sealed and confirmed.");
    return true;
}

bool verifyChain(bool verboseTrace){
    if(genesisBlock==nullptr){
        printBanner(false, "No genesis block in memory.");
        return false;
    }
    int simBal[MAX_WALLETS] = {0}, simCred[MAX_WALLETS];
    bool seen[MAX_TX] = {false};
    for(int i=0;i<MAX_WALLETS;i++){
        simCred[i]=INITIAL_CREDITS;
    }

    Block*curr = genesisBlock;
    Block*prev=nullptr;
    int expIdx = 0, visited = 0;
    while(curr!=nullptr){ //walks the whole chain checking each block
        if(verboseTrace){
            char h[HASH_HEX_LEN];
            hashToHex(curr->blockHash, h);
            cout<<CLR_CYAN<<"   [verify] Block #"<<curr->index<<" hash="<<h<<CLR_RESET<<endl;
        }
        if(curr->index!=expIdx){
            printBanner(false, "Index mismatch at block " + to_string(expIdx));
            return false;
        }
        if(expIdx==0&&curr->previousHash!=0){
            printBanner(false, "Genesis previousHash != 0");
            return false;
        }
        if(expIdx>0&&(prev==nullptr||curr->previousHash!=prev->blockHash)){
            printBanner(false, "Broken link at block " + to_string(expIdx));
            return false;
        }
        if(curr->transactionCount<0||curr->transactionCount>MAX_BLOCK_TX){
            printBanner(false, "Bad tx count at block " + to_string(expIdx));
            return false;
        }

        unsigned int leaves[MAX_BLOCK_TX];
        for(int i=0;i<curr->transactionCount;i++){
            int t = curr->transactions[i];
            if(t<0||t>=txCount||seen[t]){
                printBanner(false, "Invalid/duplicate tx at block " + to_string(expIdx));
                return false;
            }
            seen[t]=true;
            leaves[i] = hashTransaction(t);
        }
        unsigned int expMerkle=(curr->transactionCount==0) ? rudelleHash("EMPTY", 0) : computeMerkleRoot(leaves, curr->transactionCount);
        if(expMerkle!=curr->merkleRoot){
            printBanner(false, "Merkle root mismatch at block " + to_string(expIdx));
            return false;
        }
        if(computeBlockHash(curr)!=curr->blockHash){
            printBanner(false, "Block hash mismatch at block " + to_string(expIdx));
            return false;
        }

        if(expIdx==0){
            if(curr->validatorIndex!=-1||curr->validationHash!=0){
                printBanner(false, "Bad genesis metadata");
                return false;
            }
        }else{
            if(!isApprovedValidator(curr->validatorIndex)){
                printBanner(false, "Unapproved validator at block " + to_string(expIdx));
                return false;
            }
            if(curr->validationHash!=makeValidationHash(curr->blockHash, rudelleHash(walletName[curr->validatorIndex], 0))){
                printBanner(false, "PoA validationHash mismatch at block " + to_string(expIdx));
                return false;
            }
        }

        for(int i=0;i<curr->transactionCount;i++){ //replays the transactions on simulated balances
            int t = curr->transactions[i], s = txSender[t], r = txReceiver[t];
            if(r<0||r>=walletCount||txUnits[t]<=0||txFee[t]<0){
                printBanner(false, "Bad tx fields at block " + to_string(expIdx));
                return false;
            }
            if(s==-1){
                if(strcmp(txEvent[t], "SOURCE")!=0||txFee[t]!=0){
                    printBanner(false, "Bad coinbase at block " + to_string(expIdx));
                    return false;
                }
            }else{
                if(s<0||s>=walletCount||s==r){
                    printBanner(false, "Bad sender at block " + to_string(expIdx));
                    return false;
                }
                char txt[TX_TEXT_LEN];
                buildTxText(t, txt);
                if(!verifySignature(txt, txSignature[t], walletE[s], walletN[s])){
                    printBanner(false, "Invalid signature at block " + to_string(expIdx));
                    return false;
                }
                if(simBal[s]<txUnits[t]){
                    printBanner(false, "Negative balance at block " + to_string(expIdx));
                    return false;
                }
                if(simCred[s]<txFee[t]){
                    printBanner(false, "Insufficient credits at block " + to_string(expIdx));
                    return false;
                }
                simBal[s] -= txUnits[t];
                simCred[s]-=txFee[t];
                simCred[curr->validatorIndex] += txFee[t];
            }
            simBal[r]+=txUnits[t];
        }
        prev = curr;
        curr=curr->next;
        expIdx++;
        visited++;
    }
    if(visited!=chainLength){
        printBanner(false, "Chain length mismatch.");
        return false;
    }
    for(int i=0;i<walletCount;i++){ //the simulated balances must match the real ones
        if(simBal[i]!=walletBalance[i]){
            printBanner(false, "Balance drift on " + string(walletName[i]));
            return false;
        }
    }

    printBanner(true, "Chain verified: all " + to_string(visited) + " blocks intact.");
    return true;
}

void clearScreen(){
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void delayTicks(int steps){
    volatile unsigned long guard = 0;
    for(int s=0;s<steps;s++){ //busy loop that makes a short pause
        for(int k=0;k<SPIN_SPIN_COUNT;k++){
            guard += (unsigned long)(k % 3);
        }
    }
}

void printBanner(bool success, const string& msg){
    cout<<(success ? CLR_GREEN : CLR_RED)<<(success ? "  [OK] " : "  [!!] ")<<msg<<CLR_RESET<<endl;
}

void showRudelleShowcase(){
    cout<<CLR_MAGENTA<<CLR_BOLD<<"   ____            _      _      _        \n"<<"  |  _ \\ _   _  __| | ___| | ___| | ___   \n"<<"  | |_) | | | |/ _` |/ _ \\ |/ _ \\ |/ _ \\  \n"<<"  |  _ <| |_| | (_| |  __/ |  __/ |  __/  \n"<<"  |_| \\_\\\\__,_|\\__,_|\\___|_|\\___|_|\\___|  "<<CLR_RESET<<endl;
    cout<<CLR_CYAN<<"  Garment Supply Ledger"<<CLR_DIM<<" // Seed "<<TEAM_SEED<<" // PoA"<<CLR_RESET<<endl;
}

void wiggleStitchMascot(int cycles){
    const char*frames[WIGGLE_FRAMES]={"  ~*~(o_o)~*~  [stitching...]", "    ~*~(o_O)~*~[stitching...]", "      ~*~(O_o)~*~[stitching...]", "    ~*~(^-^)~*~[stitching...]"};
    for(int c=0;c<cycles;c++){
        for(int f=0;f<WIGGLE_FRAMES;f++){ //draws each frame over the last one with a carriage return
            cout<<"\r"<<CLR_MAGENTA<<frames[f]<<CLR_RESET<<flush;
            delayTicks(1);
        }
    }
    cout<<"\r                                    \r"<<flush;
}

void drawDynamicChainMap(){
    cout<<CLR_BLUE<<"\n=== LIVE CHAIN MAP ==="<<CLR_RESET<<endl;
    for(Block*c=genesisBlock;c!=nullptr;c=c->next){
        char h[HASH_HEX_LEN];
        hashToHex(c->blockHash, h);
        cout<<"[B"<<c->index<<":"<<CLR_CYAN<<h<<CLR_RESET<<"|tx:"<<c->transactionCount<<"]"<<(c->next!=nullptr ? (CLR_YELLOW + string(" ==(ptr)==> ") + CLR_RESET) : "");
    }
    cout<<"\n"<<CLR_DIM<<"  Mempool ("<<mempoolCount<<"/"<<MAX_MEMPOOL<<"): ";
    for(int i=0;i<mempoolCount;i++){
        cout<<"TX#"<<mempool[i]<<"(f"<<txFee[mempool[i]]<<") ";
    }
    cout<<CLR_RESET<<endl;
}

void playSupplyDetectiveGame(){
    if(chainLength<2){
        printBanner(false, "Add at least 1 block first.");
        return;
    }
    int tIdx = 1+(rand() % (chainLength - 1)); //picks a random block that is not genesis
    Block*target=genesisBlock;
    while(target!=nullptr&&target->index!=tIdx){
        target = target->next;
    }
    unsigned int realHash=target->blockHash;
    target->blockHash = realHash ^ 1U; //flips one bit to fake a hidden corruption
    cout<<CLR_MAGENTA<<"\n=== TAMPER DETECTIVE ==="<<CLR_RESET<<"\nGuess the corrupted block index: ";
    int guess=-1;
    cin>>guess;
    if(cin.fail()){
        cin.clear(); cin.ignore(MAX_INPUT_FLUSH, '\n'); guess = -1;
    }
    target->blockHash=realHash;//restores the real hash after the guess
    if(guess==tIdx){
        wiggleStitchMascot(2);
        printBanner(true, "Caught Block #" + to_string(tIdx) + "!");
    }else{
        printBanner(false, "It was Block #" + to_string(tIdx) + " (restored).");
    }
}
unsigned int xor32(unsigned int a, unsigned int b){
    unsigned int result = 0, place = 1;//place is the weight of the current bit
    for(int bit=0;bit<32;bit++){
        if((a % 2)!=(b % 2)){ //the bit is set only when the two bits differ
            result+=place;
        }
        a /= 2;
        b/=2;
        if(bit<31){
            place *= 2;
        }
    }
    return result;
}

unsigned int rotl32(unsigned int value, int shift){
    int normShift=shift % 32;//keeps the shift inside 0 to 31
    if(normShift<0){
        normShift += 32;
    }
    if(normShift==0){
        return value;
    }
    unsigned long long up=1, down=1;
    for(int i=0;i<normShift;i++){
        up *= 2;
    }
    for(int i=0;i<32-normShift;i++){
        down*=2;
    }
    return (unsigned int)(((unsigned long long)value*up)%MOD32 + (unsigned long long)value / down);//moves the high bits around to the low end
}

unsigned int rudelleHash(const char text[], unsigned int prevHash){
    unsigned long long sum = 0;
    int len=(int)strlen(text);
    for(int i=0;i<len;i++){//mixes every character of the text into the running sum
        int ch = (unsigned char)text[i];
        if(ch % 2==0){
            sum+=(unsigned long long)(ch + i*ch);
        }else if(i + 1<len&&(unsigned char)text[i + 1]!=0){
            sum += (unsigned int)((double)ch / (double)(unsigned char)text[i + 1]*((i + 1)*ch));
        }
        int shift=ch % 16;
        if(shift==0){
            shift = 1;//a zero shift would wipe the sum
        }
        sum = xor32((unsigned int)sum, rotl32((unsigned int)sum, shift)) % MOD31;
    }
    return xor32((unsigned int)((sum*TEAM_SEED) % MOD31), prevHash);
}

void hashToHex(unsigned int hash, char out[]){
    const char hexDigits[]="0123456789ABCDEF";
    for(int i=7;i>=0;i--){ //fills the hex string from the last digit backwards
        out[i] = hexDigits[hash % 16];
        hash/=16;
    }
    out[8] = '\0';
}

unsigned int makeValidationHash(unsigned int blockHash, unsigned int validatorHash){
    char bHex[HASH_HEX_LEN], vHex[HASH_HEX_LEN], joined[20];
    hashToHex(blockHash, bHex);
    hashToHex(validatorHash, vHex);
    strcpy(joined, bHex);
    strcat(joined, vHex);
    return rudelleHash(joined, 0);
}

int gcd(int a, int b){
    if(a<0){
        a = -a;
    }
    if(b<0){
        b=-b;
    }
    while(b!=0){
        int r = a % b;
        a=b;
        b = r;
    }
    return a;
}

long long modPow(long long base, long long exp, long long mod){
    if(mod<=0){
        return 0;
    }
    long long res = 1;
    base%=mod;
    if(base<0){
        base += mod;
    }
    for(long long i=0;i<exp;i++){
        res=(res*base) % mod;
    }
    return res;
}

void generateKeyPair(int seed, int& e, int& d, int& n){
    const int primes[]={101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197};
    int idxA = ((seed % 20)) % 20;
    int idxB=(((seed*7+3)%20)) % 20;
    if(idxB==idxA){
        idxB = (idxA + 1) % 20; //makes sure the two primes are different
    }
    int p = primes[idxA], q = primes[idxB];
    n=p*q;
    int phi = (p - 1)*(q - 1);
    e=RSA_START_E;
    while(gcd(e, phi)!=1){
        e += 2;//tries odd values until one is coprime with phi
    }
    d = 1;
    while(((long long)e*d) % phi!=1){
        d++;//searches for the private exponent
    }
}

int signText(const char text[], int d, int n){
    return (int)modPow((long long)(rudelleHash(text, 0) % (unsigned int)n), d, n);
}

bool verifySignature(const char text[], int signature, int e, int n){
    if(n<=0||signature<0){
        return false;
    }
    return modPow((long long)signature, e, n)==(long long)(rudelleHash(text, 0) % (unsigned int)n);
}

int findWallet(const char name[]){
    for(int i=0;i<walletCount;i++){
        if(strcmp(walletName[i], name)==0){
            return i;
        }
    }
    return -1;
}

int createWallet(const char name[], int isValidator){
    if(walletCount>=MAX_WALLETS||findWallet(name)!=-1||(int)strlen(name)>=NAME_LEN){
        return -1;
    }
    int idx = walletCount++;
    strcpy(walletName[idx], name);
    generateKeyPair((int)(rudelleHash(name, 0) % SEED_HASH_MOD), walletE[idx], walletD[idx], walletN[idx]);
    walletBalance[idx]=0;
    walletIsValidator[idx] = (isValidator!=0) ? 1 : 0;
    walletCredits[idx]=INITIAL_CREDITS;
    return idx;
}

void sortMempoolByFee(){
    for(int pass=0;pass<mempoolCount-1;pass++){ //bubble sort with the highest fee first
        for(int i=0;i<mempoolCount-1-pass;i++){
            int a = mempool[i], b = mempool[i + 1];
            if(txFee[a]<txFee[b]||(txFee[a]==txFee[b]&&a>b)){
                mempool[i]=b;
                mempool[i + 1] = a;
            }
        }
    }
}

int takeTopTransactions(int maxCount, int chosen[]){
    if(maxCount<=0||mempoolCount<=0){
        return 0;
    }
    sortMempoolByFee();
    int taken=(mempoolCount<maxCount) ? mempoolCount : maxCount;
    for(int i=0;i<taken;i++){
        chosen[i] = mempool[i];
    }
    for(int i=taken;i<mempoolCount;i++){ //shifts the leftover transactions to the front
        mempool[i - taken]=mempool[i];
    }
    mempoolCount -= taken;
    return taken;
}

void printBlockList(){
    cout<<CLR_BLUE<<"\n=== RUDELLE BLOCKCHAIN LEDGER ==="<<CLR_RESET<<endl;
    for(Block*c=genesisBlock;c!=nullptr;c=c->next){
        char h[HASH_HEX_LEN];
        hashToHex(c->blockHash, h);
        cout<<CLR_BOLD<<"Block #"<<c->index<<CLR_RESET<<" | tick="<<c->timestamp<<" | txs="<<c->transactionCount<<" | auth="<<(c->validatorIndex>=0 ? walletName[c->validatorIndex] : "GENESIS")<<" | hash="<<CLR_CYAN<<h<<CLR_RESET<<endl;
    }
}

void printBlockDetails(int blockIndex){
    Block*c=genesisBlock;
    while(c!=nullptr&&c->index!=blockIndex){
        c = c->next;
    }
    if(c==nullptr){
        printBanner(false, "Block not found.");
        return;
    }
    char pH[HASH_HEX_LEN], mH[HASH_HEX_LEN], bH[HASH_HEX_LEN], vH[HASH_HEX_LEN];
    hashToHex(c->previousHash, pH);
    hashToHex(c->merkleRoot, mH);
    hashToHex(c->blockHash, bH);
    hashToHex(c->validationHash, vH);
    cout<<CLR_BLUE<<"\n--- Block #"<<c->index<<" ---"<<CLR_RESET<<" auth="<<(c->validatorIndex>=0 ? walletName[c->validatorIndex] : "GENESIS")<<"\nPrev="<<pH<<" | Merkle="<<mH<<" | Hash="<<bH<<" | Val="<<vH<<endl;
    for(int i=0;i<c->transactionCount;i++){
        char line[TX_TEXT_LEN];
        buildTxText(c->transactions[i], line);
        cout<<"  ["<<i<<"] TX#"<<c->transactions[i]<<": "<<line<<endl;
    }
}
