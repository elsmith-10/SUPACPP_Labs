#include <iostream>
#include <string>
#include <vector>
#include "FiniteFunctions.h"
#include <filesystem> //To check extensions in a nice way

#include "gnuplot-iostream.h" //Needed to produce plots (not part of the course) 

using std::filesystem::path;

//Empty constructor
FiniteFunction::FiniteFunction(){
  m_RMin = -5.0;
  m_RMax = 5.0;
  this->checkPath("DefaultFunction");
  m_Integral = NULL;
}

//initialised constructor
FiniteFunction::FiniteFunction(double range_min, double range_max, std::string outfile){
  m_RMin = range_min;
  m_RMax = range_max;
  m_Integral = NULL;
  this->checkPath(outfile); //Use provided string to name output files
}

//Plots are called in the destructor
//SUPACPP note: They syntax of the plotting code is not part of the course
FiniteFunction::~FiniteFunction(){
  Gnuplot gp; //Set up gnuplot object
  this->generatePlot(gp); //Generate the plot and save it to a png using "outfile" for naming 
}

/*
###################
//Setters
###################
*/ 
void FiniteFunction::setRangeMin(double RMin) {m_RMin = RMin;};
void FiniteFunction::setRangeMax(double RMax) {m_RMax = RMax;};
void FiniteFunction::setOutfile(std::string Outfile) {this->checkPath(Outfile);};

/*
###################
//Getters
###################
*/ 
double FiniteFunction::rangeMin() {return m_RMin;};
double FiniteFunction::rangeMax() {return m_RMax;};

/*
###################
//Function eval
###################
*/ 

double FiniteFunction::invxsquared(double x) {return 1/(1+x*x);};
double FiniteFunction::callFunction(double x) {return this->invxsquared(x);}; //(overridable)



/*
###################
Integration by hand (output needed to normalise function when plotting)
###################
*/ 
double FiniteFunction::integrate(int Ndiv){ 
  //Integraor for the function using trapezoidal rule (my added comment)
  double step = (m_RMax - m_RMin)/(double)Ndiv;
  double x = m_RMin;
  double integral = 0.0;
  for (int i = 0; i < Ndiv; i++){
    integral += (this->callFunction(x) + this->callFunction(x+step))*step/2.0;
    x += step;
  } 

  return integral; 
}
double FiniteFunction::integral(int Ndiv) { //public
  if (Ndiv <= 0){
    std::cout << "Invalid number of divisions for integral, setting Ndiv to 1000" <<std::endl;
    Ndiv = 1000;
  }
  if (m_Integral == NULL || Ndiv != m_IntDiv){
    m_IntDiv = Ndiv;
    m_Integral = this->integrate(Ndiv);
    return m_Integral;
  }
  else return m_Integral; //Don't bother re-calculating integral if Ndiv is the same as the last call
}

/*
###################
//Helper functions 
###################
*/
// Generate paths from user defined stem
void FiniteFunction::checkPath(std::string outfile){
 path fp = outfile;
 m_FunctionName = fp.stem(); 
 m_OutData = m_FunctionName+".data";
 m_OutPng = m_FunctionName+".png";
}

//Print (overridable)
void FiniteFunction::printInfo(){
  std::cout << "rangeMin: " << m_RMin << std::endl;
  std::cout << "rangeMax: " << m_RMax << std::endl;
  std::cout << "integral: " << m_Integral << ", calculated using " << m_IntDiv << " divisions" << std::endl;
  std::cout << "function: " << m_FunctionName << std::endl;
}

/*
###################
//Plotting
###################
*/

//Hack because gnuplot-io can't read in custom functions, just scan over function and connect points with a line... 
void FiniteFunction::plotFunction(){
  m_function_scan = this->scanFunction(10000);
  m_plotfunction = true;
}

//Transform data points into a format gnuplot can use (histogram) and set flag to enable drawing of data to output plot
//set isdata to true (default) to plot data points in black, set to false to plot sample points in blue
void FiniteFunction::plotData(std::vector<double> &points, int Nbins, bool isdata){
  if (isdata){
    m_data = this->makeHist(points,Nbins);
    m_plotdatapoints = true;
  }
  else{
    m_samples = this->makeHist(points,Nbins);
    m_plotsamplepoints = true;
  }
}


/*
  #######################################################################################################
  ## SUPACPP Note:
  ## The three helper functions below are needed to get the correct format for plotting with gnuplot
  ## In theory you shouldn't have to touch them
  ## However it might be helpful to read through them and understand what they are doing
  #######################################################################################################
 */

//Scan over range of function using range/Nscan steps (just a hack so we can plot the function)
std::vector< std::pair<double,double> > FiniteFunction::scanFunction(int Nscan){
  std::vector< std::pair<double,double> > function_scan;
  double step = (m_RMax - m_RMin)/(double)Nscan;
  double x = m_RMin;
  //We use the integral to normalise the function points
  if (m_Integral == NULL) {
    std::cout << "Integral not set, doing it now" << std::endl;
    this->integral(Nscan);
    std::cout << "integral: " << m_Integral << ", calculated using " << Nscan << " divisions" << std::endl;
  }
  //For each scan point push back the x and y values 
  for (int i = 0; i < Nscan; i++){
    function_scan.push_back( std::make_pair(x,this->callFunction(x)/m_Integral));
    x += step;
  }
  return function_scan;
}

//Function to make histogram out of sampled x-values - use for input data and sampling
std::vector< std::pair<double,double> > FiniteFunction::makeHist(std::vector<double> &points, int Nbins){

  std::vector< std::pair<double,double> > histdata; //Plottable output shape: (midpoint,frequency)
  std::vector<int> bins(Nbins,0); //vector of Nbins ints with default value 0 
  int norm = 0;
  for (double point : points){
    //Get bin index (starting from 0) the point falls into using point value, range, and Nbins
    int bindex = static_cast<int>(floor((point-m_RMin)/((m_RMax-m_RMin)/(double)Nbins)));
    if (bindex<0 || bindex>=Nbins){
      continue;
    }
    bins[bindex]++; //weight of 1 for each data point
    norm++; //Total number of data points
  }
  double binwidth = (m_RMax-m_RMin)/(double)Nbins;
  for (int i=0; i<Nbins; i++){
    double midpoint = m_RMin + i*binwidth + binwidth/2; //Just put markers at the midpoint rather than drawing bars
    double normdata = bins[i]/((double)norm*binwidth); //Normalise with N = 1/(Ndata*binwidth)
    histdata.push_back(std::make_pair(midpoint,normdata));
  }

  //write into a text file for later use
  std::ofstream outfile;
  outfile.open(m_OutData);
  for (auto &pair : histdata){
    outfile << pair.first << " " << pair.second << std::endl;
  }
  outfile.close();

  return histdata;
}


//Function which handles generating the gnuplot output, called in destructor
//If an m_plot... flag is set, the we must have filled the related data vector
//SUPACPP note: They syntax of the plotting code is not part of the course
void FiniteFunction::generatePlot(Gnuplot &gp){
  
  std::filesystem::create_directories("Outputs/png");

  gp << "set output 'Outputs/png/" << m_FunctionName << ".png'\n";
  if (m_plotfunction==true && m_plotdatapoints==true && m_plotsamplepoints==true){
    gp << "set terminal pngcairo\n";
    gp << "set output 'Outputs/png/"<<m_FunctionName<<".png'\n"; 
    gp << "set xrange ["<<m_RMin<<":"<<m_RMax<<"]\n";
    gp << "set style line 1 lt 1 lw 2 pi 1 ps 0\n";
    gp << "plot '-' with linespoints ls 1 title '"<<m_FunctionName<<"', '-' with points ps 2 lc rgb 'blue' title 'sampled data', '-' with points ps 1 lc rgb 'black' pt 7 title 'data'\n";
    gp.send1d(m_function_scan);
    gp.send1d(m_samples);
    gp.send1d(m_data);
  }
  else if (m_plotfunction==true && m_plotdatapoints==true){
    gp << "set terminal pngcairo\n";
    gp << "set output 'Outputs/png/"<<m_FunctionName<<".png'\n"; 
    gp << "set xrange ["<<m_RMin<<":"<<m_RMax<<"]\n";
    gp << "set style line 1 lt 1 lw 2 pi 1 ps 0\n";
    gp << "plot '-' with linespoints ls 1 title '"<<m_FunctionName<<"', '-' with points ps 1 lc rgb 'black' pt 7 title 'data'\n";
    gp.send1d(m_function_scan);
    gp.send1d(m_data);
  }
  else if (m_plotfunction==true && m_plotsamplepoints==true){
    gp << "set terminal pngcairo\n";
    gp << "set output 'Outputs/png/"<<m_FunctionName<<".png'\n"; 
    gp << "set xrange ["<<m_RMin<<":"<<m_RMax<<"]\n";
    gp << "set style line 1 lt 1 lw 2 pi 1 ps 0\n";
    gp << "plot '-' with linespoints ls 1 title '"<<m_FunctionName<<"', '-' with points ps 2 lc rgb 'blue' title 'sampled data'\n";
    gp.send1d(m_function_scan);
    gp.send1d(m_samples);
  }
  else if (m_plotfunction==true){
    gp << "set terminal pngcairo\n";
    gp << "set output 'Outputs/png/"<<m_FunctionName<<".png'\n"; 
    gp << "set xrange ["<<m_RMin<<":"<<m_RMax<<"]\n";
    gp << "set style line 1 lt 1 lw 2 pi 1 ps 0\n";
    gp << "plot '-' with linespoints ls 1 title 'function'\n";
    gp.send1d(m_function_scan);
  }

  else if (m_plotdatapoints == true){
    gp << "set terminal pngcairo\n";
    gp << "set output 'Outputs/png/"<<m_FunctionName<<".png'\n"; 
    gp << "set xrange ["<<m_RMin<<":"<<m_RMax<<"]\n";
    gp << "plot '-' with points ps 1 lc rgb 'black' pt 7 title 'data'\n";
    gp.send1d(m_data);
  }

  else if (m_plotsamplepoints == true){
    gp << "set terminal pngcairo\n";
    gp << "set output 'Outputs/png/"<<m_FunctionName<<".png'\n"; 
    gp << "set xrange ["<<m_RMin<<":"<<m_RMax<<"]\n";
    gp << "plot '-' with points ps 2 lc rgb 'blue' title 'sampled data'\n";
    gp.send1d(m_samples);
  }
}


//Function to convert a vector of strings to a vector of doubles
std::vector<double> Normal::convertStringVectortoDoubleVector(const std::vector<std::string>& List){
    std::vector<double> doubleList(List.size());
    std::transform(List.begin(), List.end(), doubleList.begin(), [](const std::string& val)
    {
        return std::stod(val);
    });
    return doubleList;
}

std::vector<double> CauchyLorentz::convertStringVectortoDoubleVector(const std::vector<std::string>& List){
    std::vector<double> doubleList(List.size());
    std::transform(List.begin(), List.end(), doubleList.begin(), [](const std::string& val)
    {
        return std::stod(val);
    });
    return doubleList;
}
std::vector<double> CrystalBall::convertStringVectortoDoubleVector(const std::vector<std::string>& List){
    std::vector<double> doubleList(List.size());
    std::transform(List.begin(), List.end(), doubleList.begin(), [](const std::string& val)
    {
        return std::stod(val);
    });
    return doubleList;
}


//Normal function definition
double Normal::callFunction(double x) {

  //Get the data from the outut file of the histogram
  std::string inputfile = "/workspaces/SUPACPP_Labs/Exercises/Lab3and4/DefaultFunction.data"; //complete file path as in different directory
    std::ifstream data_file;
    std::vector<std::string> data;
    data_file.open(inputfile);

    //Create variable to write the data into
    std::vector<std::string> XList;
    std::vector<std::string> YList;

    //Read the data into the variables
    std::string line;
    std::string X_val;
    std::string Y_val;

    // Read the list and numberpair per line and split into lists.
    while (std::getline(data_file, line)) {
      std::istringstream iss(line);

      if(iss>>X_val>>Y_val) {
        XList.push_back(X_val);
        YList.push_back(Y_val);
      }
    }

    //close data file
    data_file.close();
  
   //Convert the strings to doubles
    std::vector<double> doubleX =convertStringVectortoDoubleVector(XList);
    std::vector<double> doubleY =convertStringVectortoDoubleVector(YList);

  //Compute the mean and standard deviation from the histogram data
  double num=0.0;
  for (int i=0; i<doubleX.size(); i++){
    num += doubleX[i]*doubleY[i];
  }

  double varience=0.0;
  for (int i=0; i<doubleX.size(); i++){
    varience += doubleY[i]*pow((doubleX[i]-num),2);
  } 

  double mu = num;
  double Sigma = sqrt(varience);

  return (1/(Sigma*sqrt(2*M_PI)))*exp(-0.5*pow((x-mu)/Sigma,2));

};

//Add the cauchy lorentz function
double CauchyLorentz::callFunction(double x) {
  //Get the data from the outut file of the histogram
  std::string inputfile = "/workspaces/SUPACPP_Labs/Exercises/Lab3and4/DefaultFunction.data"; //complete file path as in different directory
    std::ifstream data_file;
    std::vector<std::string> data;
    data_file.open(inputfile);

    //Create variable to write the data into
    std::vector<std::string> XList;
    std::vector<std::string> YList;

    //Read the data into the variables
    std::string line;
    std::string X_val;
    std::string Y_val;

    // Read the list and numberpair per line and split into lists.
    while (std::getline(data_file, line)) {
      std::istringstream iss(line);

      if(iss>>X_val>>Y_val) {
        XList.push_back(X_val);
        YList.push_back(Y_val);
      }
    }

    //close data file
    data_file.close();
  
   //Convert the strings to doubles
    std::vector<double> doubleX =convertStringVectortoDoubleVector(XList);
    std::vector<double> doubleY =convertStringVectortoDoubleVector(YList);

    //Calculate median and hwhm from the histogram data
    double x0 = doubleX[doubleY.size()/2];

    //Finds where fwhm occurs
    double maxY = *std::max_element(doubleY.begin(), doubleY.end());
    double halfMaxY = maxY/2.0;
    auto it = std::find_if(doubleY.begin(), doubleY.end(), [halfMaxY](double y) { return y >= halfMaxY; });
    int index = std::distance(doubleY.begin(), it);
    double gamma= std::abs(doubleX[index] - x0);

    return (1/(M_PI*gamma*(1+pow((x-x0)/gamma,2))));
};

//Create crystal ball function
double CrystalBall::callFunction(double x) {
  //Get the data from the outut file of the histogram
  std::string inputfile = "/workspaces/SUPACPP_Labs/Exercises/Lab3and4/DefaultFunction.data"; //complete file path as in different directory
    std::ifstream data_file;
    std::vector<std::string> data;
    data_file.open(inputfile);

    //Create variable to write the data into
    std::vector<std::string> XList;
    std::vector<std::string> YList;

    //Read the data into the variables
    std::string line;
    std::string X_val;
    std::string Y_val;

    // Read the list and numberpair per line and split into lists.
    while (std::getline(data_file, line)) {
      std::istringstream iss(line);

      if(iss>>X_val>>Y_val) {
        XList.push_back(X_val);
        YList.push_back(Y_val);
      }
    }

    //close data file
    data_file.close();
  
   //Convert the strings to doubles
    std::vector<double> doubleX =convertStringVectortoDoubleVector(XList);
    std::vector<double> doubleY =convertStringVectortoDoubleVector(YList);

      //Compute the mean and standard deviation from the histogram data
  double num=0.0;
  for (int i=0; i<doubleX.size(); i++){
    num += doubleX[i]*doubleY[i];
  }

  double varience=0.0;
  for (int i=0; i<doubleX.size(); i++){
    varience += doubleY[i]*pow((doubleX[i]-num),2);
  } 
  
  double mu = num;
  double Sigma = sqrt(varience);

  //set alpha as 1.0 as this is where tail starts and n as 2.0 for now
  double alpha = 1.0;
  double n = 3.0;

  //Calculate A, B, C, D and N for the function
  double A = pow((n/abs(alpha)),n)*exp(-0.5*pow(alpha,2));
  double B = n/abs(alpha) - abs(alpha);
  double C = n/(abs(alpha)*(n-1))*exp(-0.5*pow(alpha,2));
  double D = sqrt(M_PI/2)*(1+erf(alpha/sqrt(2)));
  double N = 1/(Sigma*(C+D));

  if ((x-mu)/Sigma > -alpha){
    return N*exp(-0.5*pow((x-mu)/Sigma,2));
  }
  else{
    return N*A*pow(B-(x-mu)/Sigma,-n);
  }
};
