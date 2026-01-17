#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

// ---------------------------------------------------------------
// STEP 1: Compute Energy using Sobel (simple gradient-based energy)
// ---------------------------------------------------------------
Mat computeEnergy(const Mat &img) {
    Mat gray, gx, gy, absGx, absGy, energy;

    // Convert to grayscale
    cvtColor(img, gray, COLOR_BGR2GRAY);

    // Sobel gradients in X and Y directions
    Sobel(gray, gx, CV_16S, 1, 0);
    Sobel(gray, gy, CV_16S, 0, 1);

    // Convert to absolute values
    convertScaleAbs(gx, absGx);
    convertScaleAbs(gy, absGy);

    // Combine gradients to form energy map
    add(absGx, absGy, energy);

    return energy;
}

// ---------------------------------------------------------------
// STEP 2: Dynamic Programming – find minimum-energy vertical seam
// ---------------------------------------------------------------
vector<int> findVerticalSeam(const Mat &energy) {
    int rows = energy.rows;
    int cols = energy.cols;

    // dp[i][j] = minimum energy to reach (i,j)
    vector<vector<int>> dp(rows, vector<int>(cols));

    // backtrack information to reconstruct seam
    vector<vector<int>> parent(rows, vector<int>(cols));

    // Initialize first row of DP as energy values
    for (int j = 0; j < cols; j++) {
        dp[0][j] = energy.at<uchar>(0, j);
    }

    // Fill the DP table row by row
    for (int i = 1; i < rows; i++) {
        for (int j = 0; j < cols; j++) {

            // Start by assuming coming from the top (same column)
            int bestPrev = dp[i - 1][j];
            parent[i][j] = j;

            // Check diagonal left
            if (j > 0 && dp[i - 1][j - 1] < bestPrev) {
                bestPrev = dp[i - 1][j - 1];
                parent[i][j] = j - 1;
            }

            // Check diagonal right
            if (j < cols - 1 && dp[i - 1][j + 1] < bestPrev) {
                bestPrev = dp[i - 1][j + 1];
                parent[i][j] = j + 1;
            }

            dp[i][j] = energy.at<uchar>(i, j) + bestPrev;
        }
    }

    // Find lowest-energy pixel in bottom row
    int minCol = 0;
    for (int j = 1; j < cols; j++) {
        if (dp[rows - 1][j] < dp[rows - 1][minCol])
            minCol = j;
    }

    // Reconstruct seam using parent[][]
    vector<int> seam(rows);
    seam[rows - 1] = minCol;

    for (int i = rows - 2; i >= 0; i--) {
        seam[i] = parent[i + 1][seam[i + 1]];
    }

    return seam;
}

// ---------------------------------------------------------------
// STEP 3: Remove vertical seam from image
// ---------------------------------------------------------------
Mat removeVerticalSeam(const Mat &img, const vector<int> &seam) {
    Mat output(img.rows, img.cols - 1, img.type());

    // Copy every pixel except the seam pixel
    for (int i = 0; i < img.rows; i++) {
        int colIndex = 0;
        for (int j = 0; j < img.cols; j++) {
            if (j != seam[i]) {
                output.at<Vec3b>(i, colIndex++) = img.at<Vec3b>(i, j);
            }
        }
    }

    return output;
}

// ---------------------------------------------------------------
// STEP 4: Display seam on image (for visualization only)
// ---------------------------------------------------------------
void displaySeam(Mat img, const vector<int> &seam) {
    for (int i = 0; i < img.rows; i++) {
        img.at<Vec3b>(i, seam[i]) = Vec3b(0, 0, 255); // Mark seam in red
    }

    imshow("Seam (Red)", img);
    waitKey(50);
}

// ---------------------------------------------------------------
// STEP 5: Horizontal seam = transpose → remove vertical seam
// ---------------------------------------------------------------
Mat removeHorizontalSeam(Mat &img) {
    Mat trans, result;

    transpose(img, trans);                 // Rotate image
    Mat energy = computeEnergy(trans);     // Compute energy
    vector<int> seam = findVerticalSeam(energy);
    displaySeam(trans, seam);              // Show seam
    trans = removeVerticalSeam(trans, seam);
    transpose(trans, result);              // Rotate back

    return result;
}

// ---------------------------------------------------------------
// STEP 6: Seam carving loop to remove many seams
// ---------------------------------------------------------------
Mat seamCarve(Mat img, int vertical, int horizontal) {

    // Remove vertical seams
    for (int i = 0; i < vertical; i++) {
        Mat energy = computeEnergy(img);
        vector<int> seam = findVerticalSeam(energy);
        displaySeam(img, seam);
        img = removeVerticalSeam(img, seam);
    }

    // Remove horizontal seams
    for (int i = 0; i < horizontal; i++) {
        img = removeHorizontalSeam(img);
    }

    return img;
}

// ---------------------------------------------------------------
// MAIN FUNCTION
// ---------------------------------------------------------------
int main() {

    Mat img = imread("/Users/prashantthakur/Desktop/tower.jpg");

    if (img.empty()) {
        cout << "Error: Could not load image." << endl;
        return -1;
    }

    int v, h;
    cout << "How many vertical seams to remove? ";
    cin >> v;
    cout << "How many horizontal seams to remove? ";
    cin >> h;

    cout << "Original size: " << img.cols << "x" << img.rows << endl;

    Mat result = seamCarve(img, v, h);

    cout << "Resized size: " << result.cols << "x" << result.rows << endl;

    imshow("Final Result", result);
    waitKey(0);

    return 0;
}
