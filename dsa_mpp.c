#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define MAX_USERS 100
#define MAX_SONGS 100
#define TOP_N 5
#define TOP_K 3  // For top-k similar users

//----------------------------------------------------
// Structure to store user-song ratings
//----------------------------------------------------
typedef struct {
    int numUsers;
    int numSongs;
    float ratings[MAX_USERS][MAX_SONGS];
} RatingMatrix;

//----------------------------------------------------
// Structure for heap nodes (song, predicted score)
//----------------------------------------------------
typedef struct {
    int songId;
    float score;
} HeapNode;

//----------------------------------------------------
// Min-Heap utilities
//----------------------------------------------------
void swap(HeapNode *a, HeapNode *b) {
    HeapNode temp = *a;
    *a = *b;
    *b = temp;
}

void heapify(HeapNode heap[], int n, int i) {
    int smallest = i;
    int left = 2 * i + 1;
    int right = 2 * i + 2;

    if (left < n && heap[left].score < heap[smallest].score)
        smallest = left;
    if (right < n && heap[right].score < heap[smallest].score)
        smallest = right;

    if (smallest != i) {
        swap(&heap[i], &heap[smallest]);
        heapify(heap, n, smallest);
    }
}

void insertHeap(HeapNode heap[], int *size, HeapNode node, int capacity) {
    if (*size < capacity) {
        heap[*size] = node;
        (*size)++;
        for (int i = (*size / 2) - 1; i >= 0; i--)
            heapify(heap, *size, i);
    } else if (node.score > heap[0].score) {
        heap[0] = node;
        heapify(heap, *size, 0);
    }
}

//----------------------------------------------------
// Load user ratings from file
//----------------------------------------------------
void load_user_ratings(const char *filename, RatingMatrix *R) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        exit(1);
    }

    int user, song;
    float rating;
    while (fscanf(file, "%d %d %f", &user, &song, &rating) == 3) {
        if (user < MAX_USERS && song < MAX_SONGS)
            R->ratings[user][song] = rating;
    }

    fclose(file);
}

//----------------------------------------------------
// Compute cosine similarity between two users
//----------------------------------------------------
float compute_user_similarity(int userA, int userB, const RatingMatrix *R) {
    float dot = 0, magA = 0, magB = 0;
    for (int i = 0; i < R->numSongs; i++) {
        float ra = R->ratings[userA][i];
        float rb = R->ratings[userB][i];
        dot += ra * rb;
        magA += ra * ra;
        magB += rb * rb;
    }
    if (magA == 0 || magB == 0) return 0;
    return dot / (sqrt(magA) * sqrt(magB));
}

//----------------------------------------------------
// NEW FUNCTION 1: Get top K similar users for a given user
//----------------------------------------------------
void getTopKSimilarUsers(int userId, const RatingMatrix *R, int K, int topUsers[]) {
    float similarities[MAX_USERS] = {0};

    for (int u = 0; u < R->numUsers; u++) {
        if (u != userId)
            similarities[u] = compute_user_similarity(userId, u, R);
    }

    // Simple selection of top K
    for (int k = 0; k < K; k++) {
        float maxSim = -1;
        int bestUser = -1;
        for (int u = 0; u < R->numUsers; u++) {
            if (similarities[u] > maxSim) {
                maxSim = similarities[u];
                bestUser = u;
            }
        }
        topUsers[k] = bestUser;
        similarities[bestUser] = -1; // mark as used
    }

    printf("\nTop %d similar users to User %d:\n", K, userId);
    for (int i = 0; i < K; i++)
        printf("User %d\n", topUsers[i]);
}

//----------------------------------------------------
// Recommend Top-N songs (User-based filtering)
//----------------------------------------------------
void recommend_songs_user_based(int userId, const RatingMatrix *R, int topN) {
    float similarities[MAX_USERS] = {0};

    // Step 1: Compute similarity with all other users
    for (int u = 0; u < R->numUsers; u++) {
        if (u != userId)
            similarities[u] = compute_user_similarity(userId, u, R);
    }

    // Step 2: Predict rating for each song not yet rated
    float predicted[MAX_SONGS] = {0};
    for (int song = 0; song < R->numSongs; song++) {
        if (R->ratings[userId][song] > 0) continue;

        float num = 0, den = 0;
        for (int u = 0; u < R->numUsers; u++) {
            if (R->ratings[u][song] > 0) {
                num += similarities[u] * R->ratings[u][song];
                den += fabs(similarities[u]);
            }
        }
        predicted[song] = (den > 0) ? num / den : 0;
    }

    // Step 3: Use min-heap for top N
    HeapNode heap[TOP_N];
    int heapSize = 0;

    for (int song = 0; song < R->numSongs; song++) {
        if (predicted[song] > 0) {
            HeapNode node = {song, predicted[song]};
            insertHeap(heap, &heapSize, node, topN);
        }
    }

    // Step 4: Display
    printf("\nTop %d Recommended Songs for User %d:\n", topN, userId);
    for (int i = heapSize - 1; i >= 0; i--)
        printf("Song %d -> Predicted Rating: %.2f\n", heap[i].songId, heap[i].score);
}

//----------------------------------------------------
// NEW FUNCTION 2: Recommend for a new user (array of few ratings)
//----------------------------------------------------
void recommend_for_new_user(float newUserRatings[], const RatingMatrix *R, int topN) {
   
    int tempUserId = R->numUsers;

    
    RatingMatrix tempR = *R;
    for (int i = 0; i < R->numSongs; i++)
        tempR.ratings[tempUserId][i] = newUserRatings[i];
    tempR.numUsers++;

    printf("\nRecommendations for a NEW user based on initial ratings:\n");
    recommend_songs_user_based(tempUserId, &tempR, topN);
}

//----------------------------------------------------
// Main function
//----------------------------------------------------
int main() {
    RatingMatrix R;
    memset(&R, 0, sizeof(R));
    R.numUsers = 5;
    R.numSongs = 6;

    load_user_ratings("ratings.txt", &R);

    int userId = 0;

    recommend_songs_user_based(userId, &R, TOP_N);

    // --- NEW FUNCTION 1 DEMO ---
    int topUsers[TOP_K];
    getTopKSimilarUsers(userId, &R, TOP_K, topUsers);

    // --- NEW FUNCTION 2 DEMO ---
    float newUserRatings[MAX_SONGS] = {5, 3, 0, 0, 4, 0};
    recommend_for_new_user(newUserRatings, &R, TOP_N);

    return 0;
}
