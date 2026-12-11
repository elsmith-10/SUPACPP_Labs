#include <iostream>
#include <string>
#include <vector>
#include "FiniteFunctions.h"
#include <filesystem> //To check extensions in a nice way
#include <random>

#include "gnuplot-iostream.h" //Needed to produce plots (not part of the course)

//Function to convert a vector of strings to a vector of doubles
std::vector<double> convertStringVectortoDoubleVectorMain(const std::vector<std::string>& List){
    std::vector<double> doubleList(List.size());
    std::transform(List.begin(), List.end(), doubleList.begin(), [](const std::string& val)
    {
        return std::stod(val);
    });
    return doubleList;
}  

int main(){

    std::string inputfile = "/workspaces/SUPACPP_Labs/Exercises/Lab3and4/Outputs/data/MysteryData21120.txt"; //complete file path as in different directory
    std::ifstream data_file;
    std::vector<std::string> data;
    data_file.open(inputfile);

    //Check to see the file was opened correctly
    if(!data_file.is_open()){
        std::cout << "Error openening file: " << inputfile << std::endl;
        return -1;
    }
    else{
        std::cout << "File: " << inputfile << " opened succesfully!" << std::endl;
    }

    //Create variable to write the data into
    std::vector<std::string> List;

    //Read the data into the variables
    std::string List_val;

    // Read the list and numberpair per line and split into lists.
    while (std::getline(data_file, List_val)) {
    
        List.push_back(List_val);
    }

    //Convert the strings to doubles
    std::vector<double> doubleList = convertStringVectortoDoubleVectorMain(List);

    //plot the data
   /*FiniteFunction f;
    f.setRangeMax(10.0);
    f.setRangeMin(-10.0);
    f.plotData(doubleList, 50, true);
    f.plotFunction();
    f.printInfo();*/


    /*Normal f2;
    f2.setRangeMax(10.0);
    f2.setRangeMin(-10.0);
    f2.plotData(doubleList, 50, true);
    f2.plotFunction();*/

   /* CauchyLorentz f3;
    f3.setRangeMax(10.0);
    f3.setRangeMin(-10.0);
    f3.plotData(doubleList, 50, true);
    f3.plotFunction();*/

    CrystalBall f4;
    f4.setRangeMax(10.0);
    f4.setRangeMin(-10.0);
    f4.plotData(doubleList, 50, true);
    f4.plotFunction();

    //Generate a random number from the range
    int n_random= 100;
    int r_min=-10;
    int r_max=10;

    unsigned int seed = 42
    std::mt19937 mtEngine(seed);
    std::cauchy_distribution<double> cauchyPDF(r_min, r_max);

    //Plot to a histogram the random number generations
    for (int i=0; i<n_random; i++){
        double rand_x = cauchyPDF(mtEngine)
        plotFunction(rand_x)
    }


    //close data file
    data_file.close();

    return 0;
}
