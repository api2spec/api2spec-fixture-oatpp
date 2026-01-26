#include "oatpp/web/server/HttpConnectionHandler.hpp"
#include "oatpp/network/Server.hpp"
#include "oatpp/network/tcp/server/ConnectionProvider.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class HealthDto : public oatpp::DTO {
  DTO_INIT(HealthDto, DTO)
  DTO_FIELD(String, status);
  DTO_FIELD(String, version);
};

class UserDto : public oatpp::DTO {
  DTO_INIT(UserDto, DTO)
  DTO_FIELD(Int32, id);
  DTO_FIELD(String, name);
  DTO_FIELD(String, email);
};

class PostDto : public oatpp::DTO {
  DTO_INIT(PostDto, DTO)
  DTO_FIELD(Int32, id);
  DTO_FIELD(Int32, userId);
  DTO_FIELD(String, title);
  DTO_FIELD(String, body);
};

class ErrorDto : public oatpp::DTO {
  DTO_INIT(ErrorDto, DTO)
  DTO_FIELD(String, error);
};

#include OATPP_CODEGEN_END(DTO)

#include OATPP_CODEGEN_BEGIN(ApiController)

class MyController : public oatpp::web::server::api::ApiController {
public:
  MyController(const std::shared_ptr<ObjectMapper>& objectMapper)
    : oatpp::web::server::api::ApiController(objectMapper) {}

  ENDPOINT("GET", "/health", getHealth) {
    auto dto = HealthDto::createShared();
    dto->status = "ok";
    dto->version = "0.1.0";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("GET", "/health/ready", getReady) {
    auto dto = HealthDto::createShared();
    dto->status = "ready";
    dto->version = "0.1.0";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("GET", "/users", getUsers) {
    auto users = oatpp::Vector<oatpp::Object<UserDto>>::createShared();
    auto u1 = UserDto::createShared(); u1->id = 1; u1->name = "Alice"; u1->email = "alice@example.com";
    auto u2 = UserDto::createShared(); u2->id = 2; u2->name = "Bob"; u2->email = "bob@example.com";
    users->push_back(u1); users->push_back(u2);
    return createDtoResponse(Status::CODE_200, users);
  }

  ENDPOINT("GET", "/users/{id}", getUser, PATH(Int32, id)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    auto dto = UserDto::createShared();
    dto->id = id; dto->name = "Sample User"; dto->email = "user@example.com";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("POST", "/users", createUser, BODY_DTO(Object<UserDto>, user)) {
    if (!user->name || user->name->empty() || !user->email || user->email->empty()) {
      auto error = ErrorDto::createShared();
      error->error = "Name and email are required";
      return createDtoResponse(Status::CODE_400, error);
    }
    user->id = 1;
    return createDtoResponse(Status::CODE_201, user);
  }

  ENDPOINT("PUT", "/users/{id}", updateUser, PATH(Int32, id), BODY_DTO(Object<UserDto>, user)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    user->id = id;
    return createDtoResponse(Status::CODE_200, user);
  }

  ENDPOINT("DELETE", "/users/{id}", deleteUser, PATH(Int32, id)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    return createResponse(Status::CODE_204, "");
  }

  ENDPOINT("GET", "/users/{userId}/posts", getUserPosts, PATH(Int32, userId)) {
    if (userId == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    auto posts = oatpp::Vector<oatpp::Object<PostDto>>::createShared();
    auto p = PostDto::createShared(); p->id = 1; p->userId = userId; p->title = "User Post"; p->body = "Content";
    posts->push_back(p);
    return createDtoResponse(Status::CODE_200, posts);
  }

  ENDPOINT("GET", "/posts", getPosts) {
    auto posts = oatpp::Vector<oatpp::Object<PostDto>>::createShared();
    auto p1 = PostDto::createShared(); p1->id = 1; p1->userId = 1; p1->title = "First Post"; p1->body = "Hello world";
    auto p2 = PostDto::createShared(); p2->id = 2; p2->userId = 1; p2->title = "Second Post"; p2->body = "Another post";
    posts->push_back(p1); posts->push_back(p2);
    return createDtoResponse(Status::CODE_200, posts);
  }

  ENDPOINT("GET", "/posts/{id}", getPost, PATH(Int32, id)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "Post not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    auto dto = PostDto::createShared();
    dto->id = id; dto->userId = 1; dto->title = "Sample Post"; dto->body = "Post body";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("POST", "/posts", createPost, BODY_DTO(Object<PostDto>, post)) {
    if (!post->title || post->title->empty() || !post->body || post->body->empty()) {
      auto error = ErrorDto::createShared();
      error->error = "Title and body are required";
      return createDtoResponse(Status::CODE_400, error);
    }
    post->id = 1;
    return createDtoResponse(Status::CODE_201, post);
  }
};

#include OATPP_CODEGEN_END(ApiController)

void run() {
  auto objectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
  auto router = oatpp::web::server::HttpRouter::createShared();
  auto controller = std::make_shared<MyController>(objectMapper);
  router->addController(controller);
  auto connectionHandler = oatpp::web::server::HttpConnectionHandler::createShared(router);
  auto connectionProvider = oatpp::network::tcp::server::ConnectionProvider::createShared({"0.0.0.0", 8080});
  oatpp::network::Server server(connectionProvider, connectionHandler);
  OATPP_LOGI("Server", "Running on port 8080");
  server.run();
}

int main() {
  oatpp::base::Environment::init();
  run();
  oatpp::base::Environment::destroy();
  return 0;
}
