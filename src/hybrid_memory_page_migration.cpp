#include <iostream>
using namespace std;

const int MAX_ACCESS_COUNT = 500;
const int MAX_PAGE_COUNT = 500;
const int DRAM_READ_COST = 1;
const int DRAM_WRITE_COST = 1;
const int NVM_READ_COST = 3;
const int NVM_WRITE_COST = 6;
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

void initializePageArray(Page pages[])
{
    int index = 0;
    while (index < MAX_PAGE_COUNT)
    {
        pages[index].pageNumber = -1;
        pages[index].validStatus = 0;
        pages[index].inDram = 0;
        pages[index].inNvm = 0;
        pages[index].readCount = 0;
        pages[index].writeCount = 0;
        pages[index].totalAccessCount = 0;
        pages[index].lastUsedIndex = -1;
        pages[index].dirtyBit = 0;
        pages[index].migrationCount = 0;
        index = index + 1;
    }
}

void initializeResult(SimulationResult &result)
{
    int index = 0;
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
    while (index < MAX_PAGE_COUNT)
    {
        result.finalDramPages[index] = -1;
        result.finalNvmPages[index] = -1;
        index = index + 1;
    }
}

int findPageIndex(Page pages[], int pageCount, int pageNumber)
{
    int index = 0;
    while (index < pageCount)
    {
        if (pages[index].pageNumber == pageNumber)
        {
            return index;
        }
        index = index + 1;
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
    pages[pageCount].pageNumber = pageNumber;
    pages[pageCount].validStatus = 0;
    pages[pageCount].inDram = 0;
    pages[pageCount].inNvm = 0;
    pages[pageCount].readCount = 0;
    pages[pageCount].writeCount = 0;
    pages[pageCount].totalAccessCount = 0;
    pages[pageCount].lastUsedIndex = -1;
    pages[pageCount].dirtyBit = 0;
    pages[pageCount].migrationCount = 0;
    pageIndex = pageCount;
    pageCount = pageCount + 1;
    return pageIndex;
}

int countPagesInDram(Page pages[], int pageCount)
{
    int index = 0;
    int usedPages = 0;
    while (index < pageCount)
    {
        if (pages[index].inDram == 1)
        {
            usedPages = usedPages + 1;
        }
        index = index + 1;
    }
    return usedPages;
}

int countPagesInNvm(Page pages[], int pageCount)
{
    int index = 0;
    int usedPages = 0;
    while (index < pageCount)
    {
        if (pages[index].inNvm == 1)
        {
            usedPages = usedPages + 1;
        }
        index = index + 1;
    }
    return usedPages;
}

void printMemoryContents(Page pages[], int pageCount, int printDram)
{
    int index = 0;
    int firstValue = 1;
    cout << "[ ";
    while (index < pageCount)
    {
        if (printDram == 1 && pages[index].inDram == 1)
        {
            if (firstValue == 0)
            {
                cout << " ";
            }
            cout << pages[index].pageNumber;
            firstValue = 0;
        }
        if (printDram == 0 && pages[index].inNvm == 1)
        {
            if (firstValue == 0)
            {
                cout << " ";
            }
            cout << pages[index].pageNumber;
            firstValue = 0;
        }
        index = index + 1;
    }
    if (firstValue == 1)
    {
        cout << "empty";
    }
    cout << " ]";
}

void storeFinalMemoryContents(Page pages[], int pageCount, SimulationResult &result)
{
    int index = 0;
    int dramIndex = 0;
    int nvmIndex = 0;
    while (index < pageCount)
    {
        if (pages[index].inDram == 1)
        {
            result.finalDramPages[dramIndex] = pages[index].pageNumber;
            dramIndex = dramIndex + 1;
        }
        if (pages[index].inNvm == 1)
        {
            result.finalNvmPages[nvmIndex] = pages[index].pageNumber;
            nvmIndex = nvmIndex + 1;
        }
        index = index + 1;
    }
    result.finalDramCount = dramIndex;
    result.finalNvmCount = nvmIndex;
}

int calculateRecencyWeight(Page pages[], int pageIndex, int currentAccessIndex)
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
    int recencyWeight = calculateRecencyWeight(pages, pageIndex, currentAccessIndex);
    int frequencyWeight = pages[pageIndex].totalAccessCount / 2;
    int writeWeight = pages[pageIndex].writeCount * 3;
    int dirtyWeight = 0;
    int migrationPenalty = MIGRATION_COST + pages[pageIndex].migrationCount * 2;
    int score;
    if (pages[pageIndex].dirtyBit == 1)
    {
        dirtyWeight = 2;
    }
    score = hotness + recencyWeight + frequencyWeight + writeWeight + dirtyWeight - migrationPenalty;
    return score;
}

int computeProjectedMigrationScore(int projectedTotalAccessCount, int projectedWriteCount, int projectedDirtyBit, int migrationCount)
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
    score = hotness + recencyWeight + frequencyWeight + writeWeight + dirtyWeight - migrationPenalty;
    return score;
}

int computeRetentionScore(Page pages[], int pageIndex, int currentAccessIndex)
{
    int baseHotness = pages[pageIndex].totalAccessCount;
    int recencyWeight = calculateRecencyWeight(pages, pageIndex, currentAccessIndex);
    int writeWeight = pages[pageIndex].writeCount * 2;
    int dirtyWeight = 0;
    int migrationPenalty = pages[pageIndex].migrationCount;
    int score;
    if (pages[pageIndex].dirtyBit == 1)
    {
        dirtyWeight = 2;
    }
    score = baseHotness + recencyWeight + writeWeight + dirtyWeight - migrationPenalty;
    return score;
}

int selectLeastRecentlyUsedDramPage(Page pages[], int pageCount)
{
    int index = 0;
    int selectedIndex = -1;
    while (index < pageCount)
    {
        if (pages[index].inDram == 1)
        {
            if (selectedIndex == -1)
            {
                selectedIndex = index;
            }
            else
            {
                if (pages[index].lastUsedIndex < pages[selectedIndex].lastUsedIndex)
                {
                    selectedIndex = index;
                }
                else
                {
                    if (pages[index].lastUsedIndex == pages[selectedIndex].lastUsedIndex)
                    {
                        if (pages[index].totalAccessCount < pages[selectedIndex].totalAccessCount)
                        {
                            selectedIndex = index;
                        }
                    }
                }
            }
        }
        index = index + 1;
    }
    return selectedIndex;
}

int selectLeastRecentlyUsedNvmPage(Page pages[], int pageCount)
{
    int index = 0;
    int selectedIndex = -1;
    while (index < pageCount)
    {
        if (pages[index].inNvm == 1)
        {
            if (selectedIndex == -1)
            {
                selectedIndex = index;
            }
            else
            {
                if (pages[index].lastUsedIndex < pages[selectedIndex].lastUsedIndex)
                {
                    selectedIndex = index;
                }
                else
                {
                    if (pages[index].lastUsedIndex == pages[selectedIndex].lastUsedIndex)
                    {
                        if (pages[index].totalAccessCount < pages[selectedIndex].totalAccessCount)
                        {
                            selectedIndex = index;
                        }
                    }
                }
            }
        }
        index = index + 1;
    }
    return selectedIndex;
}

int selectImprovedDramVictim(Page pages[], int pageCount, int currentAccessIndex)
{
    int index = 0;
    int selectedIndex = -1;
    int selectedScore = 0;
    while (index < pageCount)
    {
        if (pages[index].inDram == 1)
        {
            int currentScore = computeRetentionScore(pages, index, currentAccessIndex);
            if (selectedIndex == -1)
            {
                selectedIndex = index;
                selectedScore = currentScore;
            }
            else
            {
                if (currentScore < selectedScore)
                {
                    selectedIndex = index;
                    selectedScore = currentScore;
                }
                else
                {
                    if (currentScore == selectedScore)
                    {
                        if (pages[index].lastUsedIndex < pages[selectedIndex].lastUsedIndex)
                        {
                            selectedIndex = index;
                            selectedScore = currentScore;
                        }
                    }
                }
            }
        }
        index = index + 1;
    }
    return selectedIndex;
}

int selectImprovedNvmVictim(Page pages[], int pageCount, int currentAccessIndex)
{
    int index = 0;
    int selectedIndex = -1;
    int selectedScore = 0;
    while (index < pageCount)
    {
        if (pages[index].inNvm == 1)
        {
            int coldScore = pages[index].totalAccessCount + calculateRecencyWeight(pages, index, currentAccessIndex) + pages[index].writeCount;
            if (selectedIndex == -1)
            {
                selectedIndex = index;
                selectedScore = coldScore;
            }
            else
            {
                if (coldScore < selectedScore)
                {
                    selectedIndex = index;
                    selectedScore = coldScore;
                }
                else
                {
                    if (coldScore == selectedScore)
                    {
                        if (pages[index].lastUsedIndex < pages[selectedIndex].lastUsedIndex)
                        {
                            selectedIndex = index;
                            selectedScore = coldScore;
                        }
                    }
                }
            }
        }
        index = index + 1;
    }
    return selectedIndex;
}

int isPageInNvm(Page pages[], int pageIndex)
{
    if (pageIndex < 0)
    {
        return 0;
    }
    if (pages[pageIndex].inNvm == 1)
    {
        return 1;
    }
    return 0;
}

int isNvmFull(Page pages[], int pageCount, int nvmCapacity)
{
    if (countPagesInNvm(pages, pageCount) >= nvmCapacity)
    {
        return 1;
    }
    return 0;
}

int selectNvmVictimForTransfer(Page pages[], int pageCount, int currentAccessIndex, int useImprovedPolicy)
{
    if (useImprovedPolicy == 1)
    {
        return selectImprovedNvmVictim(pages, pageCount, currentAccessIndex);
    }
    return selectLeastRecentlyUsedNvmPage(pages, pageCount);
}

void movePageToNvm(Page pages[], int pageIndex)
{
    pages[pageIndex].validStatus = 1;
    pages[pageIndex].inDram = 0;
    pages[pageIndex].inNvm = 1;
}

void movePageToDram(Page pages[], int pageIndex)
{
    pages[pageIndex].validStatus = 1;
    pages[pageIndex].inDram = 1;
    pages[pageIndex].inNvm = 0;
}

void removePageFromHybridMemory(Page pages[], int pageIndex)
{
    pages[pageIndex].validStatus = 0;
    pages[pageIndex].inDram = 0;
    pages[pageIndex].inNvm = 0;
    pages[pageIndex].dirtyBit = 0;
}

void safelyMovePageFromDramToNvm(Page pages[], int pageCount, int pageIndex, int nvmCapacity, int currentAccessIndex, int useImprovedPolicy)
{
    if (pageIndex < 0)
    {
        return;
    }
    if (isPageInNvm(pages, pageIndex) == 0)
    {
        if (isNvmFull(pages, pageCount, nvmCapacity) == 1)
        {
            int evictedNvmIndex = selectNvmVictimForTransfer(pages, pageCount, currentAccessIndex, useImprovedPolicy);
            if (evictedNvmIndex != -1 && evictedNvmIndex != pageIndex)
            {
                cout << "NVM replacement: Page " << pages[evictedNvmIndex].pageNumber << " removed from NVM\n";
                removePageFromHybridMemory(pages, evictedNvmIndex);
            }
        }
    }
    movePageToNvm(pages, pageIndex);
}

void printResultSummary(SimulationResult result, const char heading[])
{
    int index = 0;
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
    while (index < result.finalDramCount)
    {
        if (index > 0)
        {
            cout << " ";
        }
        cout << result.finalDramPages[index];
        index = index + 1;
    }
    if (result.finalDramCount == 0)
    {
        cout << "empty";
    }
    cout << " ]\n";
    index = 0;
    cout << "Final NVM contents: [ ";
    while (index < result.finalNvmCount)
    {
        if (index > 0)
        {
            cout << " ";
        }
        cout << result.finalNvmPages[index];
        index = index + 1;
    }
    if (result.finalNvmCount == 0)
    {
        cout << "empty";
    }
    cout << " ]\n";
}

void updateThreshold(int &currentThreshold, int migrationFlags[], int nvmFlags[], int faultFlags[], int currentAccessIndex)
{
    int windowPosition = currentAccessIndex % ADAPTIVE_WINDOW;
    int migrationSum = 0;
    int nvmSum = 0;
    int faultSum = 0;
    int index = 0;
    while (index < ADAPTIVE_WINDOW)
    {
        migrationSum = migrationSum + migrationFlags[index];
        nvmSum = nvmSum + nvmFlags[index];
        faultSum = faultSum + faultFlags[index];
        index = index + 1;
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
    if (currentThreshold < MIN_IMPROVED_THRESHOLD)
    {
        currentThreshold = MIN_IMPROVED_THRESHOLD;
    }
    if (currentThreshold > MAX_IMPROVED_THRESHOLD)
    {
        currentThreshold = MAX_IMPROVED_THRESHOLD;
    }
}

SimulationResult runBaselineSimulation(int pageReferenceSequence[], int accessTypeSequence[], int accessCount, int dramCapacity, int nvmCapacity, int baselineThreshold)
{
    Page pages[MAX_PAGE_COUNT];
    SimulationResult result;
    int pageCount = 0;
    int accessIndex = 0;
    initializePageArray(pages);
    initializeResult(result);

    cout << "\n";
    cout << "================ BASELINE SIMULATION ================\n";
    cout << "Baseline policy: fixed hotness threshold with simple LRU-style DRAM eviction\n";

    while (accessIndex < accessCount)
    {
        int currentPageNumber = pageReferenceSequence[accessIndex];
        int currentAccessType = accessTypeSequence[accessIndex];
        int pageIndex = ensurePageRecord(pages, pageCount, currentPageNumber);
        int migrationHappened = 0;

        cout << "\n";
        cout << "Access " << accessIndex + 1 << ": Page " << currentPageNumber;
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
            result.totalDramHits = result.totalDramHits + 1;
            result.totalDramAccesses = result.totalDramAccesses + 1;
            if (currentAccessType == 0)
            {
                result.totalDramReads = result.totalDramReads + 1;
                result.totalCost = result.totalCost + DRAM_READ_COST;
                pages[pageIndex].readCount = pages[pageIndex].readCount + 1;
            }
            else
            {
                result.totalDramWrites = result.totalDramWrites + 1;
                result.totalCost = result.totalCost + DRAM_WRITE_COST;
                pages[pageIndex].writeCount = pages[pageIndex].writeCount + 1;
                pages[pageIndex].dirtyBit = 1;
            }
            pages[pageIndex].totalAccessCount = pages[pageIndex].totalAccessCount + 1;
            pages[pageIndex].lastUsedIndex = accessIndex;
        }
        else
        {
            if (pages[pageIndex].inNvm == 1)
            {
                cout << "Result: NVM hit\n";
            }
            else
            {
                int currentNvmUsage;
                int evictedNvmIndex;
                cout << "Result: Page fault\n";
                result.totalPageFaults = result.totalPageFaults + 1;
                currentNvmUsage = countPagesInNvm(pages, pageCount);
                if (currentNvmUsage >= nvmCapacity)
                {
                    evictedNvmIndex = selectLeastRecentlyUsedNvmPage(pages, pageCount);
                    if (evictedNvmIndex != -1)
                    {
                        cout << "NVM replacement: Page " << pages[evictedNvmIndex].pageNumber << " removed from NVM\n";
                        removePageFromHybridMemory(pages, evictedNvmIndex);
                    }
                }
                movePageToNvm(pages, pageIndex);
                pages[pageIndex].lastUsedIndex = accessIndex;
            }

            result.totalNvmAccesses = result.totalNvmAccesses + 1;
            if (currentAccessType == 0)
            {
                result.totalNvmReads = result.totalNvmReads + 1;
                result.totalCost = result.totalCost + NVM_READ_COST;
                pages[pageIndex].readCount = pages[pageIndex].readCount + 1;
            }
            else
            {
                result.totalNvmWrites = result.totalNvmWrites + 1;
                result.totalCost = result.totalCost + NVM_WRITE_COST;
                pages[pageIndex].writeCount = pages[pageIndex].writeCount + 1;
                pages[pageIndex].dirtyBit = 1;
            }
            pages[pageIndex].totalAccessCount = pages[pageIndex].totalAccessCount + 1;
            pages[pageIndex].lastUsedIndex = accessIndex;

            if (dramCapacity > 0 && pages[pageIndex].totalAccessCount >= baselineThreshold && pages[pageIndex].inDram == 0)
            {
                int currentDramUsage = countPagesInDram(pages, pageCount);
                if (currentDramUsage >= dramCapacity)
                {
                    int evictedDramIndex = selectLeastRecentlyUsedDramPage(pages, pageCount);
                    if (evictedDramIndex != -1 && evictedDramIndex != pageIndex)
                    {
                        cout << "DRAM replacement: Page " << pages[evictedDramIndex].pageNumber << " moved from DRAM to NVM\n";
                        safelyMovePageFromDramToNvm(pages, pageCount, evictedDramIndex, nvmCapacity, accessIndex, 0);
                    }
                }
                movePageToDram(pages, pageIndex);
                pages[pageIndex].migrationCount = pages[pageIndex].migrationCount + 1;
                result.totalMigrations = result.totalMigrations + 1;
                result.totalCost = result.totalCost + MIGRATION_COST;
                migrationHappened = 1;
                cout << "Migration: Page " << pages[pageIndex].pageNumber << " moved from NVM to DRAM\n";
            }
        }

        if (migrationHappened == 0)
        {
            cout << "Migration: No migration\n";
        }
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
    printResultSummary(result, "Baseline Final Summary");
    return result;
}

SimulationResult runImprovedSimulation(int pageReferenceSequence[], int accessTypeSequence[], int accessCount, int dramCapacity, int nvmCapacity, int initialThreshold)
{
    Page pages[MAX_PAGE_COUNT];
    SimulationResult result;
    int pageCount = 0;
    int accessIndex = 0;
    int currentThreshold = initialThreshold;
    int migrationFlags[ADAPTIVE_WINDOW];
    int nvmFlags[ADAPTIVE_WINDOW];
    int faultFlags[ADAPTIVE_WINDOW];
    int windowIndex = 0;

    initializePageArray(pages);
    initializeResult(result);

    while (windowIndex < ADAPTIVE_WINDOW)
    {
        migrationFlags[windowIndex] = 0;
        nvmFlags[windowIndex] = 0;
        faultFlags[windowIndex] = 0;
        windowIndex = windowIndex + 1;
    }

    if (currentThreshold < MIN_IMPROVED_THRESHOLD)
    {
        currentThreshold = MIN_IMPROVED_THRESHOLD;
    }
    if (currentThreshold > MAX_IMPROVED_THRESHOLD)
    {
        currentThreshold = MAX_IMPROVED_THRESHOLD;
    }

    cout << "\n";
    cout << "================ IMPROVED SIMULATION ================\n";
    cout << "Improved policy: read and write aware scoring with adaptive threshold and cost-aware migration\n";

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
        int projectedWriteCount = 0;
        int projectedTotalAccessCount = 0;
        int projectedDirtyBit = 0;
        int tryPreMigration = 0;

        migrationFlags[windowPosition] = 0;
        nvmFlags[windowPosition] = 0;
        faultFlags[windowPosition] = 0;

        cout << "\n";
        cout << "Access " << accessIndex + 1 << ": Page " << currentPageNumber;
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
            result.totalDramHits = result.totalDramHits + 1;
            result.totalDramAccesses = result.totalDramAccesses + 1;
            if (currentAccessType == 0)
            {
                result.totalDramReads = result.totalDramReads + 1;
                result.totalCost = result.totalCost + DRAM_READ_COST;
                pages[pageIndex].readCount = pages[pageIndex].readCount + 1;
            }
            else
            {
                result.totalDramWrites = result.totalDramWrites + 1;
                result.totalCost = result.totalCost + DRAM_WRITE_COST;
                pages[pageIndex].writeCount = pages[pageIndex].writeCount + 1;
                pages[pageIndex].dirtyBit = 1;
            }
            pages[pageIndex].totalAccessCount = pages[pageIndex].totalAccessCount + 1;
            pages[pageIndex].lastUsedIndex = accessIndex;
            priorityScore = computeRetentionScore(pages, pageIndex, accessIndex);
            cout << "Retention score of page " << pages[pageIndex].pageNumber << ": " << priorityScore << "\n";
        }
        else
        {
            if (pages[pageIndex].inNvm == 1)
            {
                cout << "Result: NVM hit\n";
            }
            else
            {
                int currentNvmUsage;
                int evictedNvmIndex;
                cout << "Result: Page fault\n";
                result.totalPageFaults = result.totalPageFaults + 1;
                pageFaultHappened = 1;
                currentNvmUsage = countPagesInNvm(pages, pageCount);
                if (currentNvmUsage >= nvmCapacity)
                {
                    evictedNvmIndex = selectImprovedNvmVictim(pages, pageCount, accessIndex);
                    if (evictedNvmIndex != -1)
                    {
                        cout << "NVM replacement: Page " << pages[evictedNvmIndex].pageNumber << " removed from NVM\n";
                        removePageFromHybridMemory(pages, evictedNvmIndex);
                    }
                }
                movePageToNvm(pages, pageIndex);
                pages[pageIndex].lastUsedIndex = accessIndex;
            }

            projectedWriteCount = pages[pageIndex].writeCount;
            projectedTotalAccessCount = pages[pageIndex].totalAccessCount + 1;
            projectedDirtyBit = pages[pageIndex].dirtyBit;
            if (currentAccessType == 1)
            {
                projectedWriteCount = projectedWriteCount + 1;
                projectedDirtyBit = 1;
                tryPreMigration = 1;
            }
            priorityScore = computeProjectedMigrationScore(projectedTotalAccessCount, projectedWriteCount, projectedDirtyBit, pages[pageIndex].migrationCount);
            cout << "Priority score of page " << pages[pageIndex].pageNumber << ": " << priorityScore << "\n";

            if (tryPreMigration == 1 && dramCapacity > 0 && priorityScore > currentThreshold)
            {
                int currentDramUsage = countPagesInDram(pages, pageCount);
                int allowedMigration = 1;
                int victimIndex = -1;
                if (currentDramUsage >= dramCapacity)
                {
                    int victimScore;
                    victimIndex = selectImprovedDramVictim(pages, pageCount, accessIndex);
                    if (victimIndex != -1)
                    {
                        victimScore = computeRetentionScore(pages, victimIndex, accessIndex);
                        cout << "Lowest DRAM retention score: Page " << pages[victimIndex].pageNumber << " score " << victimScore << "\n";
                        if (priorityScore <= victimScore + 1)
                        {
                            allowedMigration = 0;
                        }
                    }
                }
                if (allowedMigration == 1)
                {
                    if (victimIndex != -1 && victimIndex != pageIndex)
                    {
                        cout << "DRAM replacement: Page " << pages[victimIndex].pageNumber << " moved from DRAM to NVM\n";
                        safelyMovePageFromDramToNvm(pages, pageCount, victimIndex, nvmCapacity, accessIndex, 1);
                    }
                    movePageToDram(pages, pageIndex);
                    pages[pageIndex].migrationCount = pages[pageIndex].migrationCount + 1;
                    result.totalMigrations = result.totalMigrations + 1;
                    result.totalCost = result.totalCost + MIGRATION_COST;
                    migrationHappened = 1;
                    cout << "Migration: Page " << pages[pageIndex].pageNumber << " moved from NVM to DRAM before the write access\n";
                }
                else
                {
                    cout << "Migration decision: Pre-write migration skipped because replacement cost is too high\n";
                }
            }

            if (pages[pageIndex].inDram == 1)
            {
                result.totalDramHits = result.totalDramHits + 1;
                result.totalDramAccesses = result.totalDramAccesses + 1;
                if (currentAccessType == 0)
                {
                    result.totalDramReads = result.totalDramReads + 1;
                    result.totalCost = result.totalCost + DRAM_READ_COST;
                    pages[pageIndex].readCount = pages[pageIndex].readCount + 1;
                }
                else
                {
                    result.totalDramWrites = result.totalDramWrites + 1;
                    result.totalCost = result.totalCost + DRAM_WRITE_COST;
                    pages[pageIndex].writeCount = pages[pageIndex].writeCount + 1;
                    pages[pageIndex].dirtyBit = 1;
                }
                pages[pageIndex].totalAccessCount = pages[pageIndex].totalAccessCount + 1;
                pages[pageIndex].lastUsedIndex = accessIndex;
            }
            else
            {
                nvmAccessHappened = 1;
                result.totalNvmAccesses = result.totalNvmAccesses + 1;
                if (currentAccessType == 0)
                {
                    result.totalNvmReads = result.totalNvmReads + 1;
                    result.totalCost = result.totalCost + NVM_READ_COST;
                    pages[pageIndex].readCount = pages[pageIndex].readCount + 1;
                }
                else
                {
                    result.totalNvmWrites = result.totalNvmWrites + 1;
                    result.totalCost = result.totalCost + NVM_WRITE_COST;
                    pages[pageIndex].writeCount = pages[pageIndex].writeCount + 1;
                    pages[pageIndex].dirtyBit = 1;
                }
                pages[pageIndex].totalAccessCount = pages[pageIndex].totalAccessCount + 1;
                pages[pageIndex].lastUsedIndex = accessIndex;

                priorityScore = computeMigrationScore(pages, pageIndex, accessIndex);

                if (currentAccessType == 0 && dramCapacity > 0 && priorityScore > currentThreshold)
                {
                    int currentDramUsage = countPagesInDram(pages, pageCount);
                    int allowedMigration = 1;
                    int victimIndex = -1;
                    if (currentDramUsage >= dramCapacity)
                    {
                        int victimScore;
                        victimIndex = selectImprovedDramVictim(pages, pageCount, accessIndex);
                        if (victimIndex != -1)
                        {
                            victimScore = computeRetentionScore(pages, victimIndex, accessIndex);
                            cout << "Lowest DRAM retention score: Page " << pages[victimIndex].pageNumber << " score " << victimScore << "\n";
                            if (priorityScore <= victimScore + 1)
                            {
                                allowedMigration = 0;
                            }
                        }
                    }
                    if (allowedMigration == 1)
                    {
                        if (victimIndex != -1 && victimIndex != pageIndex)
                        {
                            cout << "DRAM replacement: Page " << pages[victimIndex].pageNumber << " moved from DRAM to NVM\n";
                            safelyMovePageFromDramToNvm(pages, pageCount, victimIndex, nvmCapacity, accessIndex, 1);
                        }
                        movePageToDram(pages, pageIndex);
                        pages[pageIndex].migrationCount = pages[pageIndex].migrationCount + 1;
                        result.totalMigrations = result.totalMigrations + 1;
                        result.totalCost = result.totalCost + MIGRATION_COST;
                        migrationHappened = 1;
                        cout << "Migration: Page " << pages[pageIndex].pageNumber << " moved from NVM to DRAM\n";
                    }
                    else
                    {
                        cout << "Migration decision: Skipped because migration benefit does not justify replacement cost\n";
                    }
                }
                else
                {
                    if (currentAccessType == 0)
                    {
                        cout << "Migration decision: Skipped because priority score is not above threshold\n";
                    }
                }
            }
        }

        migrationFlags[windowPosition] = migrationHappened;
        nvmFlags[windowPosition] = nvmAccessHappened;
        faultFlags[windowPosition] = pageFaultHappened;
        updateThreshold(currentThreshold, migrationFlags, nvmFlags, faultFlags, accessIndex);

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

void printComparison(SimulationResult baselineResult, SimulationResult improvedResult)
{
    int costDifference = baselineResult.totalCost - improvedResult.totalCost;
    cout << "\n";
    cout << "================ COMPARISON SECTION ================\n";
    cout << "Baseline total cost: " << baselineResult.totalCost << "\n";
    cout << "Improved total cost: " << improvedResult.totalCost << "\n";
    cout << "Cost difference (baseline - improved): " << costDifference << "\n";
    cout << "Baseline migrations: " << baselineResult.totalMigrations << "\n";
    cout << "Improved migrations: " << improvedResult.totalMigrations << "\n";
    cout << "Baseline NVM writes: " << baselineResult.totalNvmWrites << "\n";
    cout << "Improved NVM writes: " << improvedResult.totalNvmWrites << "\n";
    cout << "Baseline DRAM hits: " << baselineResult.totalDramHits << "\n";
    cout << "Improved DRAM hits: " << improvedResult.totalDramHits << "\n";
    if (improvedResult.totalCost < baselineResult.totalCost)
    {
        cout << "Improved strategy performed better: YES\n";
    }
    else
    {
        if (improvedResult.totalCost == baselineResult.totalCost && improvedResult.totalNvmWrites < baselineResult.totalNvmWrites)
        {
            cout << "Improved strategy performed better: YES\n";
        }
        else
        {
            cout << "Improved strategy performed better: NO\n";
        }
    }
}

int main()
{
    int accessCount;
    int pageReferenceSequence[MAX_ACCESS_COUNT];
    int accessTypeSequence[MAX_ACCESS_COUNT];
    int dramCapacity;
    int nvmCapacity;
    int baselineThreshold;
    int improvedThreshold;
    int index = 0;

    cout << "Performance Improvement of Hybrid Memory Systems Using Intelligent Page Migration\n";
    cout << "Lightweight intelligent page migration simulator inspired by hybrid memory research\n\n";
    cout << "Enter total number of memory accesses: ";
    cin >> accessCount;

    if (accessCount <= 0 || accessCount > MAX_ACCESS_COUNT)
    {
        cout << "Invalid access count. Maximum supported accesses: " << MAX_ACCESS_COUNT << "\n";
        return 0;
    }

    cout << "Enter page reference sequence:\n";
    while (index < accessCount)
    {
        cin >> pageReferenceSequence[index];
        index = index + 1;
    }

    index = 0;
    cout << "Enter access type sequence using 0 for read and 1 for write:\n";
    while (index < accessCount)
    {
        cin >> accessTypeSequence[index];
        if (accessTypeSequence[index] != 0 && accessTypeSequence[index] != 1)
        {
            cout << "Invalid access type detected at position " << index + 1 << ". Use only 0 or 1.\n";
            return 0;
        }
        index = index + 1;
    }

    cout << "Enter DRAM capacity: ";
    cin >> dramCapacity;
    cout << "Enter NVM capacity: ";
    cin >> nvmCapacity;
    cout << "Enter baseline hotness threshold: ";
    cin >> baselineThreshold;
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
    if (baselineThreshold <= 0)
    {
        cout << "Invalid baseline threshold.\n";
        return 0;
    }
    if (improvedThreshold <= 0)
    {
        cout << "Invalid improved threshold.\n";
        return 0;
    }

    SimulationResult baselineResult = runBaselineSimulation(pageReferenceSequence, accessTypeSequence, accessCount, dramCapacity, nvmCapacity, baselineThreshold);
    SimulationResult improvedResult = runImprovedSimulation(pageReferenceSequence, accessTypeSequence, accessCount, dramCapacity, nvmCapacity, improvedThreshold);
    printComparison(baselineResult, improvedResult);

    return 0;
}
