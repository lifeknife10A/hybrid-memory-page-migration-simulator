#include <iostream>
using namespace std;

const int MAX_ACCESS_COUNT = 500;
const int MAX_PAGE_COUNT = 500;
const int DRAM_READ_COST = 1;
const int DRAM_WRITE_COST = 1;
const int NVM_READ_COST = 3;
const int NVM_WRITE_COST = 12;
const int MIGRATION_COST = 4;
const int ADAPTIVE_WINDOW = 5;
const int MIN_IMPROVED_THRESHOLD = 4;
const int MAX_IMPROVED_THRESHOLD = 30;

struct Page
{
    int pageNumber;
    int validStatus;
    int inDram;
    int inNvm;
    int readCount;
    int writeCount;
    int totalAccessCount;
    int lastUsedIndex;
    int dirtyBit;
    int migrationCount;
};

struct SimulationResult
{
    int totalDramReads;
    int totalDramWrites;
    int totalNvmReads;
    int totalNvmWrites;
    int totalDramAccesses;
    int totalNvmAccesses;
    int totalMigrations;
    int totalPageFaults;
    int totalCost;
    int totalDramHits;
    int finalDramCount;
    int finalNvmCount;
    int finalDramPages[MAX_PAGE_COUNT];
    int finalNvmPages[MAX_PAGE_COUNT];
};

void fillIntegerArray(int values[], int size, int value)
{
    int currentIndex = 0;
    while (currentIndex < size)
    {
        values[currentIndex] = value;
        currentIndex = currentIndex + 1;
    }
}

void resetPage(Page &page)
{
    page.pageNumber = -1;
    page.validStatus = 0;
    page.inDram = 0;
    page.inNvm = 0;
    page.readCount = 0;
    page.writeCount = 0;
    page.totalAccessCount = 0;
    page.lastUsedIndex = -1;
    page.dirtyBit = 0;
    page.migrationCount = 0;
}

void initializePageArray(Page pages[])
{
    int currentIndex = 0;
    while (currentIndex < MAX_PAGE_COUNT)
    {
        resetPage(pages[currentIndex]);
        currentIndex = currentIndex + 1;
    }
}

void initializeResult(SimulationResult &result)
{
    result.totalDramReads = 0;
    result.totalDramWrites = 0;
    result.totalNvmReads = 0;
    result.totalNvmWrites = 0;
    result.totalDramAccesses = 0;
    result.totalNvmAccesses = 0;
    result.totalMigrations = 0;
    result.totalPageFaults = 0;
    result.totalCost = 0;
    result.totalDramHits = 0;
    result.finalDramCount = 0;
    result.finalNvmCount = 0;
    fillIntegerArray(result.finalDramPages, MAX_PAGE_COUNT, -1);
    fillIntegerArray(result.finalNvmPages, MAX_PAGE_COUNT, -1);
}

int findPageIndex(Page pages[], int pageCount, int pageNumber)
{
    int currentIndex = 0;
    while (currentIndex < pageCount)
    {
        if (pages[currentIndex].pageNumber == pageNumber)
        {
            return currentIndex;
        }
        currentIndex = currentIndex + 1;
    }
    return -1;
}

int ensurePageRecord(Page pages[], int &pageCount, int pageNumber)
{
    int pageIndex = findPageIndex(pages, pageCount, pageNumber);
    if (pageIndex != -1)
    {
        return pageIndex;
    }
    if (pageCount >= MAX_PAGE_COUNT)
    {
        return -1;
    }
    resetPage(pages[pageCount]);
    pages[pageCount].pageNumber = pageNumber;
    pageIndex = pageCount;
    pageCount = pageCount + 1;
    return pageIndex;
}

int countPagesInMemory(Page pages[], int pageCount, int countDramPages)
{
    int currentIndex = 0;
    int usedPages = 0;
    while (currentIndex < pageCount)
    {
        if (countDramPages == 1 && pages[currentIndex].inDram == 1)
        {
            usedPages = usedPages + 1;
        }
        if (countDramPages == 0 && pages[currentIndex].inNvm == 1)
        {
            usedPages = usedPages + 1;
        }
        currentIndex = currentIndex + 1;
    }
    return usedPages;
}

void printMemoryContents(Page pages[], int pageCount, int printDram)
{
    int currentIndex = 0;
    int firstValue = 1;
    cout << "[ ";
    while (currentIndex < pageCount)
    {
        if (printDram == 1 && pages[currentIndex].inDram == 1)
        {
            if (firstValue == 0)
            {
                cout << " ";
            }
            cout << pages[currentIndex].pageNumber;
            firstValue = 0;
        }
        if (printDram == 0 && pages[currentIndex].inNvm == 1)
        {
            if (firstValue == 0)
            {
                cout << " ";
            }
            cout << pages[currentIndex].pageNumber;
            firstValue = 0;
        }
        currentIndex = currentIndex + 1;
    }
    if (firstValue == 1)
    {
        cout << "empty";
    }
    cout << " ]";
}

void storeFinalMemoryContents(Page pages[], int pageCount,
                              SimulationResult &result)
{
    int currentIndex = 0;
    int dramIndex = 0;
    int nvmIndex = 0;
    while (currentIndex < pageCount)
    {
        if (pages[currentIndex].inDram == 1)
        {
            result.finalDramPages[dramIndex] = pages[currentIndex].pageNumber;
            dramIndex = dramIndex + 1;
        }
        if (pages[currentIndex].inNvm == 1)
        {
            result.finalNvmPages[nvmIndex] = pages[currentIndex].pageNumber;
            nvmIndex = nvmIndex + 1;
        }
        currentIndex = currentIndex + 1;
    }
    result.finalDramCount = dramIndex;
    result.finalNvmCount = nvmIndex;
}

int calculateRecencyWeight(Page pages[], int pageIndex,
                           int currentAccessIndex)
{
    int gap;
    int weight;
    if (pages[pageIndex].lastUsedIndex == -1)
    {
        return 1;
    }
    gap = currentAccessIndex - pages[pageIndex].lastUsedIndex;
    if (gap < 0)
    {
        gap = 0;
    }
    weight = 6 - gap;
    if (weight < 1)
    {
        weight = 1;
    }
    if (weight > 5)
    {
        weight = 5;
    }
    return weight;
}

int computeMigrationScore(Page pages[], int pageIndex, int currentAccessIndex)
{
    int hotness = pages[pageIndex].totalAccessCount;
    int recencyWeight = calculateRecencyWeight(pages, pageIndex,
                                               currentAccessIndex);
    int frequencyWeight = pages[pageIndex].totalAccessCount / 2;
    int writeWeight = pages[pageIndex].writeCount * 3;
    int dirtyWeight = 0;
    int migrationPenalty = MIGRATION_COST +
                           pages[pageIndex].migrationCount * 2;
    int score;
    if (pages[pageIndex].dirtyBit == 1)
    {
        dirtyWeight = 2;
    }
    score = hotness + recencyWeight + frequencyWeight + writeWeight +
            dirtyWeight - migrationPenalty;
    return score;
}

int computeProjectedMigrationScore(int projectedTotalAccessCount,
                                   int projectedWriteCount,
                                   int projectedDirtyBit,
                                   int migrationCount)
{
    int hotness = projectedTotalAccessCount;
    int recencyWeight = 5;
    int frequencyWeight = projectedTotalAccessCount / 2;
    int writeWeight = projectedWriteCount * 3;
    int dirtyWeight = 0;
    int migrationPenalty = MIGRATION_COST + migrationCount * 2;
    int score;
    if (projectedDirtyBit == 1)
    {
        dirtyWeight = 2;
    }
    score = hotness + recencyWeight + frequencyWeight + writeWeight +
            dirtyWeight - migrationPenalty;
    return score;
}

int computeRetentionScore(Page pages[], int pageIndex, int currentAccessIndex)
{
    int baseHotness = pages[pageIndex].totalAccessCount;
    int recencyWeight = calculateRecencyWeight(pages, pageIndex,
                                               currentAccessIndex);
    int writeWeight = pages[pageIndex].writeCount * 2;
    int dirtyWeight = 0;
    int migrationPenalty = pages[pageIndex].migrationCount;
    int score;
    if (pages[pageIndex].dirtyBit == 1)
    {
        dirtyWeight = 2;
    }
    score = baseHotness + recencyWeight + writeWeight +
            dirtyWeight - migrationPenalty;
    return score;
}

int selectImprovedVictim(Page pages[], int pageCount,
                         int currentAccessIndex, int selectDramVictim)
{
    int currentIndex = 0;
    int selectedIndex = -1;
    int selectedScore = 0;
    while (currentIndex < pageCount)
    {
        int currentScore;
        int pageIsCandidate = 0;
        if (selectDramVictim == 1 && pages[currentIndex].inDram == 1)
        {
            currentScore = computeRetentionScore(pages, currentIndex,
                                                 currentAccessIndex);
            pageIsCandidate = 1;
        }
        else
        {
            if (selectDramVictim == 0 && pages[currentIndex].inNvm == 1)
            {
                currentScore = pages[currentIndex].totalAccessCount +
                               calculateRecencyWeight(pages, currentIndex,
                                                      currentAccessIndex) +
                               pages[currentIndex].writeCount;
                pageIsCandidate = 1;
            }
        }

        if (pageIsCandidate == 1)
        {
            if (selectedIndex == -1)
            {
                selectedIndex = currentIndex;
                selectedScore = currentScore;
            }
            else
            {
                if (currentScore < selectedScore)
                {
                    selectedIndex = currentIndex;
                    selectedScore = currentScore;
                }
                else
                {
                    if (currentScore == selectedScore)
                    {
                        if (pages[currentIndex].lastUsedIndex <
                            pages[selectedIndex].lastUsedIndex)
                        {
                            selectedIndex = currentIndex;
                            selectedScore = currentScore;
                        }
                    }
                }
            }
        }
        currentIndex = currentIndex + 1;
    }
    return selectedIndex;
}

void placePage(Page pages[], int pageIndex, int placeInDram)
{
    pages[pageIndex].validStatus = 1;
    if (placeInDram == 1)
    {
        pages[pageIndex].inDram = 1;
        pages[pageIndex].inNvm = 0;
    }
    else
    {
        pages[pageIndex].inDram = 0;
        pages[pageIndex].inNvm = 1;
    }
}

void removePageFromHybridMemory(Page pages[], int pageIndex)
{
    pages[pageIndex].validStatus = 0;
    pages[pageIndex].inDram = 0;
    pages[pageIndex].inNvm = 0;
    pages[pageIndex].dirtyBit = 0;
}

void safelyMovePageFromDramToNvm(Page pages[], int pageCount, int pageIndex,
                                 int nvmCapacity, int currentAccessIndex)
{
    if (pageIndex < 0)
    {
        return;
    }
    if (pages[pageIndex].inNvm == 0)
    {
        if (countPagesInMemory(pages, pageCount, 0) >= nvmCapacity)
        {
            int evictedNvmIndex = selectImprovedVictim(pages, pageCount,
                                                       currentAccessIndex, 0);
            if (evictedNvmIndex != -1 && evictedNvmIndex != pageIndex)
            {
                cout << "NVM replacement: Page "
                     << pages[evictedNvmIndex].pageNumber
                     << " removed from NVM\n";
                removePageFromHybridMemory(pages, evictedNvmIndex);
            }
        }
    }
    placePage(pages, pageIndex, 0);
}

void updatePageAccessStats(Page pages[], int pageIndex, int currentAccessType,
                           int accessIndex)
{
    if (currentAccessType == 0)
    {
        pages[pageIndex].readCount = pages[pageIndex].readCount + 1;
    }
    else
    {
        pages[pageIndex].writeCount = pages[pageIndex].writeCount + 1;
        pages[pageIndex].dirtyBit = 1;
    }
    pages[pageIndex].totalAccessCount = pages[pageIndex].totalAccessCount + 1;
    pages[pageIndex].lastUsedIndex = accessIndex;
}

void recordAccess(Page pages[], int pageIndex, int currentAccessType,
                  int accessIndex, int servedFromDram,
                  SimulationResult &result)
{
    if (servedFromDram == 1)
    {
        result.totalDramHits = result.totalDramHits + 1;
        result.totalDramAccesses = result.totalDramAccesses + 1;
        if (currentAccessType == 0)
        {
            result.totalDramReads = result.totalDramReads + 1;
            result.totalCost = result.totalCost + DRAM_READ_COST;
        }
        else
        {
            result.totalDramWrites = result.totalDramWrites + 1;
            result.totalCost = result.totalCost + DRAM_WRITE_COST;
        }
    }
    else
    {
        result.totalNvmAccesses = result.totalNvmAccesses + 1;
        if (currentAccessType == 0)
        {
            result.totalNvmReads = result.totalNvmReads + 1;
            result.totalCost = result.totalCost + NVM_READ_COST;
        }
        else
        {
            result.totalNvmWrites = result.totalNvmWrites + 1;
            result.totalCost = result.totalCost + NVM_WRITE_COST;
        }
    }
    updatePageAccessStats(pages, pageIndex, currentAccessType, accessIndex);
}

void handlePageFault(Page pages[], int pageCount, int pageIndex, int accessIndex,
                     int nvmCapacity, SimulationResult &result)
{
    int evictedNvmIndex;
    cout << "Result: Page fault\n";
    result.totalPageFaults = result.totalPageFaults + 1;
    if (countPagesInMemory(pages, pageCount, 0) >= nvmCapacity)
    {
        evictedNvmIndex = selectImprovedVictim(pages, pageCount,
                                               accessIndex, 0);
        if (evictedNvmIndex != -1)
        {
            cout << "NVM replacement: Page "
                 << pages[evictedNvmIndex].pageNumber
                 << " removed from NVM\n";
            removePageFromHybridMemory(pages, evictedNvmIndex);
        }
    }
    placePage(pages, pageIndex, 0);
    pages[pageIndex].lastUsedIndex = accessIndex;
}

void clampThreshold(int &currentThreshold)
{
    if (currentThreshold < MIN_IMPROVED_THRESHOLD)
    {
        currentThreshold = MIN_IMPROVED_THRESHOLD;
    }
    if (currentThreshold > MAX_IMPROVED_THRESHOLD)
    {
        currentThreshold = MAX_IMPROVED_THRESHOLD;
    }
}

int tryMovePageToDram(Page pages[], int pageCount, int pageIndex,
                      int accessIndex, int dramCapacity, int nvmCapacity,
                      int priorityScore, int preWriteMigration,
                      SimulationResult &result)
{
    int currentDramUsage = countPagesInMemory(pages, pageCount, 1);
    int allowedMigration = 1;
    int victimIndex = -1;
    if (currentDramUsage >= dramCapacity)
    {
        int victimScore;
        victimIndex = selectImprovedVictim(pages, pageCount,
                                           accessIndex, 1);
        if (victimIndex != -1)
        {
            victimScore = computeRetentionScore(pages, victimIndex,
                                                accessIndex);
            cout << "Lowest DRAM retention score: Page "
                 << pages[victimIndex].pageNumber
                 << " score " << victimScore << "\n";
            if (priorityScore <= victimScore + 1)
            {
                allowedMigration = 0;
            }
        }
    }
    if (allowedMigration == 0)
    {
        if (preWriteMigration == 1)
        {
            cout << "Migration decision: Pre-write migration skipped because replacement cost is too high\n";
        }
        else
        {
            cout << "Migration decision: Skipped because migration benefit does not justify replacement cost\n";
        }
        return 0;
    }

    if (victimIndex != -1 && victimIndex != pageIndex)
    {
        cout << "DRAM replacement: Page "
             << pages[victimIndex].pageNumber
             << " moved from DRAM to NVM\n";
        safelyMovePageFromDramToNvm(pages, pageCount, victimIndex,
                                    nvmCapacity, accessIndex);
    }
    placePage(pages, pageIndex, 1);
    pages[pageIndex].migrationCount = pages[pageIndex].migrationCount + 1;
    result.totalMigrations = result.totalMigrations + 1;
    result.totalCost = result.totalCost + MIGRATION_COST;
    if (preWriteMigration == 1)
    {
        cout << "Migration: Page " << pages[pageIndex].pageNumber
             << " moved from NVM to DRAM before the write access\n";
    }
    else
    {
        cout << "Migration: Page " << pages[pageIndex].pageNumber
             << " moved from NVM to DRAM\n";
    }
    return 1;
}

void printResultSummary(SimulationResult result, const char heading[])
{
    int currentIndex = 0;
    cout << "\n";
    cout << heading << "\n";
    cout << "Total DRAM reads: " << result.totalDramReads << "\n";
    cout << "Total DRAM writes: " << result.totalDramWrites << "\n";
    cout << "Total NVM reads: " << result.totalNvmReads << "\n";
    cout << "Total NVM writes: " << result.totalNvmWrites << "\n";
    cout << "Total DRAM accesses: " << result.totalDramAccesses << "\n";
    cout << "Total NVM accesses: " << result.totalNvmAccesses << "\n";
    cout << "Total migrations: " << result.totalMigrations << "\n";
    cout << "Total page faults: " << result.totalPageFaults << "\n";
    cout << "Total cost: " << result.totalCost << "\n";
    cout << "Final DRAM contents: [ ";
    while (currentIndex < result.finalDramCount)
    {
        if (currentIndex > 0)
        {
            cout << " ";
        }
        cout << result.finalDramPages[currentIndex];
        currentIndex = currentIndex + 1;
    }
    if (result.finalDramCount == 0)
    {
        cout << "empty";
    }
    cout << " ]\n";
    currentIndex = 0;
    cout << "Final NVM contents: [ ";
    while (currentIndex < result.finalNvmCount)
    {
        if (currentIndex > 0)
        {
            cout << " ";
        }
        cout << result.finalNvmPages[currentIndex];
        currentIndex = currentIndex + 1;
    }
    if (result.finalNvmCount == 0)
    {
        cout << "empty";
    }
    cout << " ]\n";
}

void updateThreshold(int &currentThreshold, int migrationFlags[],
                     int nvmFlags[], int faultFlags[])
{
    int currentIndex = 0;
    int migrationSum = 0;
    int nvmSum = 0;
    int faultSum = 0;
    while (currentIndex < ADAPTIVE_WINDOW)
    {
        migrationSum = migrationSum + migrationFlags[currentIndex];
        nvmSum = nvmSum + nvmFlags[currentIndex];
        faultSum = faultSum + faultFlags[currentIndex];
        currentIndex = currentIndex + 1;
    }
    if (migrationSum >= 3)
    {
        currentThreshold = currentThreshold + 1;
    }
    else
    {
        if (nvmSum + faultSum >= 4)
        {
            currentThreshold = currentThreshold - 1;
        }
    }
    clampThreshold(currentThreshold);
}

SimulationResult runImprovedSimulation(int pageReferenceSequence[],
                                       int accessTypeSequence[],
                                       int accessCount,
                                       int dramCapacity,
                                       int nvmCapacity,
                                       int initialThreshold)
{
    Page pages[MAX_PAGE_COUNT];
    SimulationResult result;
    int pageCount = 0;
    int accessIndex = 0;
    int currentThreshold = initialThreshold;
    int migrationFlags[ADAPTIVE_WINDOW];
    int nvmFlags[ADAPTIVE_WINDOW];
    int faultFlags[ADAPTIVE_WINDOW];

    initializePageArray(pages);
    initializeResult(result);
    fillIntegerArray(migrationFlags, ADAPTIVE_WINDOW, 0);
    fillIntegerArray(nvmFlags, ADAPTIVE_WINDOW, 0);
    fillIntegerArray(faultFlags, ADAPTIVE_WINDOW, 0);
    clampThreshold(currentThreshold);

    cout << "\n";
    cout << "================ IMPROVED SIMULATION ================\n";
    cout << "Improved policy: read and write aware scoring with "
            "adaptive threshold and cost-aware migration\n";

    while (accessIndex < accessCount)
    {
        int currentPageNumber = pageReferenceSequence[accessIndex];
        int currentAccessType = accessTypeSequence[accessIndex];
        int pageIndex = ensurePageRecord(pages, pageCount, currentPageNumber);
        int migrationHappened = 0;
        int pageFaultHappened = 0;
        int nvmAccessHappened = 0;
        int priorityScore = 0;
        int windowPosition = accessIndex % ADAPTIVE_WINDOW;
        int projectedWriteCount;
        int projectedTotalAccessCount;
        int projectedDirtyBit;

        migrationFlags[windowPosition] = 0;
        nvmFlags[windowPosition] = 0;
        faultFlags[windowPosition] = 0;

        cout << "\n";
        cout << "Access " << accessIndex + 1 << ": Page "
             << currentPageNumber;
        if (currentAccessType == 0)
        {
            cout << " Read\n";
        }
        else
        {
            cout << " Write\n";
        }

        if (pageIndex == -1)
        {
            cout << "Page table capacity exceeded. Simulation stopped.\n";
            break;
        }

        if (pages[pageIndex].inDram == 1)
        {
            cout << "Result: DRAM hit\n";
            recordAccess(pages, pageIndex, currentAccessType,
                         accessIndex, 1, result);
            priorityScore = computeRetentionScore(pages, pageIndex,
                                                  accessIndex);
            cout << "Retention score of page "
                 << pages[pageIndex].pageNumber << ": "
                 << priorityScore << "\n";
        }
        else
        {
            if (pages[pageIndex].inNvm == 1)
            {
                cout << "Result: NVM hit\n";
            }
            else
            {
                handlePageFault(pages, pageCount, pageIndex, accessIndex,
                                nvmCapacity, result);
                pageFaultHappened = 1;
            }

            projectedWriteCount = pages[pageIndex].writeCount;
            projectedTotalAccessCount = pages[pageIndex].totalAccessCount + 1;
            projectedDirtyBit = pages[pageIndex].dirtyBit;
            if (currentAccessType == 1)
            {
                projectedWriteCount = projectedWriteCount + 1;
                projectedDirtyBit = 1;
            }

            priorityScore = computeProjectedMigrationScore(
                projectedTotalAccessCount, projectedWriteCount,
                projectedDirtyBit, pages[pageIndex].migrationCount);
            cout << "Priority score of page "
                 << pages[pageIndex].pageNumber << ": "
                 << priorityScore << "\n";

            if (currentAccessType == 1 &&
                dramCapacity > 0 &&
                priorityScore > currentThreshold)
            {
                migrationHappened = tryMovePageToDram(
                    pages, pageCount, pageIndex, accessIndex, dramCapacity,
                    nvmCapacity, priorityScore, 1, result);
            }

            if (pages[pageIndex].inDram == 1)
            {
                recordAccess(pages, pageIndex, currentAccessType,
                             accessIndex, 1, result);
            }
            else
            {
                nvmAccessHappened = 1;
                recordAccess(pages, pageIndex, currentAccessType,
                             accessIndex, 0, result);
                priorityScore = computeMigrationScore(pages, pageIndex,
                                                      accessIndex);

                if (currentAccessType == 0 &&
                    dramCapacity > 0 &&
                    priorityScore > currentThreshold)
                {
                    migrationHappened = tryMovePageToDram(
                        pages, pageCount, pageIndex, accessIndex, dramCapacity,
                        nvmCapacity, priorityScore, 0, result);
                }
                else
                {
                    if (currentAccessType == 0)
                    {
                        cout << "Migration decision: Skipped because "
                                "priority score is not above threshold\n";
                    }
                }
            }
        }

        migrationFlags[windowPosition] = migrationHappened;
        nvmFlags[windowPosition] = nvmAccessHappened;
        faultFlags[windowPosition] = pageFaultHappened;
        updateThreshold(currentThreshold, migrationFlags, nvmFlags,
                        faultFlags);

        if (migrationHappened == 0)
        {
            cout << "Migration: No migration\n";
        }
        cout << "Current threshold: " << currentThreshold << "\n";
        cout << "Current DRAM contents: ";
        printMemoryContents(pages, pageCount, 1);
        cout << "\n";
        cout << "Current NVM contents: ";
        printMemoryContents(pages, pageCount, 0);
        cout << "\n";
        cout << "Running cost: " << result.totalCost << "\n";

        accessIndex = accessIndex + 1;
    }

    storeFinalMemoryContents(pages, pageCount, result);
    printResultSummary(result, "Improved Final Summary");
    return result;
}

int main()
{
    int accessCount;
    int pageReferenceSequence[MAX_ACCESS_COUNT];
    int accessTypeSequence[MAX_ACCESS_COUNT];
    int dramCapacity;
    int nvmCapacity;
    int improvedThreshold;
    int currentIndex = 0;

    cout << "Performance Improvement of Hybrid Memory Systems Using "
            "Intelligent Page Migration\n";
    cout << "Improved hybrid memory page migration simulator\n\n";
    cout << "Enter total number of memory accesses: ";
    cin >> accessCount;

    if (accessCount <= 0 || accessCount > MAX_ACCESS_COUNT)
    {
        cout << "Invalid access count. Maximum supported accesses: "
             << MAX_ACCESS_COUNT << "\n";
        return 0;
    }

    cout << "Enter page reference sequence:\n";
    while (currentIndex < accessCount)
    {
        cin >> pageReferenceSequence[currentIndex];
        currentIndex = currentIndex + 1;
    }

    currentIndex = 0;
    cout << "Enter access type sequence using 0 for read and 1 for write:\n";
    while (currentIndex < accessCount)
    {
        cin >> accessTypeSequence[currentIndex];
        if (accessTypeSequence[currentIndex] != 0 &&
            accessTypeSequence[currentIndex] != 1)
        {
            cout << "Invalid access type detected at position "
                 << currentIndex + 1 << ". Use only 0 or 1.\n";
            return 0;
        }
        currentIndex = currentIndex + 1;
    }

    cout << "Enter DRAM capacity: ";
    cin >> dramCapacity;
    cout << "Enter NVM capacity: ";
    cin >> nvmCapacity;
    cout << "Enter improved initial threshold: ";
    cin >> improvedThreshold;

    if (dramCapacity < 0 || dramCapacity > MAX_PAGE_COUNT)
    {
        cout << "Invalid DRAM capacity.\n";
        return 0;
    }
    if (nvmCapacity <= 0 || nvmCapacity > MAX_PAGE_COUNT)
    {
        cout << "Invalid NVM capacity.\n";
        return 0;
    }
    if (improvedThreshold <= 0)
    {
        cout << "Invalid improved threshold.\n";
        return 0;
    }

    runImprovedSimulation(pageReferenceSequence, accessTypeSequence,
                          accessCount, dramCapacity, nvmCapacity,
                          improvedThreshold);

    return 0;
}
