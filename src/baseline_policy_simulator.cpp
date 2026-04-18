#include <iostream>
using namespace std;

const int MAX_ACCESS_COUNT = 500;
const int MAX_PAGE_COUNT = 500;
const int DRAM_READ_COST = 1;
const int DRAM_WRITE_COST = 1;
const int NVM_READ_COST = 3;
const int NVM_WRITE_COST = 12;
const int MIGRATION_COST = 4;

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

void storeFinalMemoryContents(Page pages[], int pageCount,
                              SimulationResult &result)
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
                if (pages[index].lastUsedIndex <
                    pages[selectedIndex].lastUsedIndex)
                {
                    selectedIndex = index;
                }
                else
                {
                    if (pages[index].lastUsedIndex ==
                        pages[selectedIndex].lastUsedIndex)
                    {
                        if (pages[index].totalAccessCount <
                            pages[selectedIndex].totalAccessCount)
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
                if (pages[index].lastUsedIndex <
                    pages[selectedIndex].lastUsedIndex)
                {
                    selectedIndex = index;
                }
                else
                {
                    if (pages[index].lastUsedIndex ==
                        pages[selectedIndex].lastUsedIndex)
                    {
                        if (pages[index].totalAccessCount <
                            pages[selectedIndex].totalAccessCount)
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

void safelyMovePageFromDramToNvm(Page pages[], int pageCount, int pageIndex,
                                 int nvmCapacity)
{
    if (pageIndex < 0)
    {
        return;
    }
    if (pages[pageIndex].inNvm == 0)
    {
        if (countPagesInNvm(pages, pageCount) >= nvmCapacity)
        {
            int evictedNvmIndex = selectLeastRecentlyUsedNvmPage(pages,
                                                                 pageCount);
            if (evictedNvmIndex != -1 && evictedNvmIndex != pageIndex)
            {
                cout << "NVM replacement: Page "
                     << pages[evictedNvmIndex].pageNumber
                     << " removed from NVM\n";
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

SimulationResult runBaselineSimulation(int pageReferenceSequence[],
                                       int accessTypeSequence[],
                                       int accessCount,
                                       int dramCapacity,
                                       int nvmCapacity,
                                       int baselineThreshold)
{
    Page pages[MAX_PAGE_COUNT];
    SimulationResult result;
    int pageCount = 0;
    int accessIndex = 0;
    initializePageArray(pages);
    initializeResult(result);

    cout << "\n";
    cout << "================ BASELINE SIMULATION ================\n";
    cout << "Baseline policy: fixed hotness threshold with simple "
            "LRU-style DRAM eviction\n";

    while (accessIndex < accessCount)
    {
        int currentPageNumber = pageReferenceSequence[accessIndex];
        int currentAccessType = accessTypeSequence[accessIndex];
        int pageIndex = ensurePageRecord(pages, pageCount, currentPageNumber);
        int migrationHappened = 0;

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
            pages[pageIndex].totalAccessCount =
                pages[pageIndex].totalAccessCount + 1;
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
                    evictedNvmIndex = selectLeastRecentlyUsedNvmPage(pages,
                                                                     pageCount);
                    if (evictedNvmIndex != -1)
                    {
                        cout << "NVM replacement: Page "
                             << pages[evictedNvmIndex].pageNumber
                             << " removed from NVM\n";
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
            pages[pageIndex].totalAccessCount =
                pages[pageIndex].totalAccessCount + 1;
            pages[pageIndex].lastUsedIndex = accessIndex;

            if (dramCapacity > 0 &&
                pages[pageIndex].totalAccessCount >= baselineThreshold &&
                pages[pageIndex].inDram == 0)
            {
                int currentDramUsage = countPagesInDram(pages, pageCount);
                if (currentDramUsage >= dramCapacity)
                {
                    int evictedDramIndex = selectLeastRecentlyUsedDramPage(
                        pages, pageCount);
                    if (evictedDramIndex != -1 &&
                        evictedDramIndex != pageIndex)
                    {
                        cout << "DRAM replacement: Page "
                             << pages[evictedDramIndex].pageNumber
                             << " moved from DRAM to NVM\n";
                        safelyMovePageFromDramToNvm(pages, pageCount,
                                                    evictedDramIndex,
                                                    nvmCapacity);
                    }
                }
                movePageToDram(pages, pageIndex);
                pages[pageIndex].migrationCount =
                    pages[pageIndex].migrationCount + 1;
                result.totalMigrations = result.totalMigrations + 1;
                result.totalCost = result.totalCost + MIGRATION_COST;
                migrationHappened = 1;
                cout << "Migration: Page " << pages[pageIndex].pageNumber
                     << " moved from NVM to DRAM\n";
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

int main()
{
    int accessCount;
    int pageReferenceSequence[MAX_ACCESS_COUNT];
    int accessTypeSequence[MAX_ACCESS_COUNT];
    int dramCapacity;
    int nvmCapacity;
    int baselineThreshold;
    int index = 0;

    cout << "Performance Improvement of Hybrid Memory Systems Using "
            "Intelligent Page Migration\n";
    cout << "Baseline hybrid memory page migration simulator\n\n";
    cout << "Enter total number of memory accesses: ";
    cin >> accessCount;

    if (accessCount <= 0 || accessCount > MAX_ACCESS_COUNT)
    {
        cout << "Invalid access count. Maximum supported accesses: "
             << MAX_ACCESS_COUNT << "\n";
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
        if (accessTypeSequence[index] != 0 &&
            accessTypeSequence[index] != 1)
        {
            cout << "Invalid access type detected at position "
                 << index + 1 << ". Use only 0 or 1.\n";
            return 0;
        }
        index = index + 1;
    }

    cout << "Enter DRAM capacity: ";
    cin >> dramCapacity;
    cout << "Enter NVM capacity: ";
    cin >> nvmCapacity;
    cout << "Enter baseline threshold: ";
    cin >> baselineThreshold;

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

    runBaselineSimulation(pageReferenceSequence, accessTypeSequence,
                          accessCount, dramCapacity, nvmCapacity,
                          baselineThreshold);

    return 0;
}
