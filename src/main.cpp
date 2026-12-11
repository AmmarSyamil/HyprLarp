#include "app/Application.hpp"

int main(int argc, char* argv[]) {
    return HyprLarp::App::Application{}.run(argc, argv);
}
