#pragma once
#include <yyjson.h>
#include <cmath>
#include <map>
#include <string>
#include <variant>
#include <vector>
#include <stdexcept>
namespace live {
struct Json {
 using Array=std::vector<Json>; using Object=std::map<std::string,Json>;
 std::variant<std::nullptr_t,bool,double,std::string,Array,Object> v=nullptr;
 Json()=default; Json(bool x):v(x){} Json(int x):v(double(x)){} Json(double x):v(x){} Json(const char*x):v(std::string(x)){} Json(std::string x):v(std::move(x)){} Json(Array x):v(std::move(x)){} Json(Object x):v(std::move(x)){}
 bool has(const std::string& k)const {auto p=std::get_if<Object>(&v);return p&&p->count(k);}
 const Json& at(const std::string& k)const {return std::get<Object>(v).at(k);} Json& operator[](const std::string& k){if(!std::holds_alternative<Object>(v))v=Object{};return std::get<Object>(v)[k];}
 std::string str()const{return std::get<std::string>(v);} double num()const{double n=std::get<double>(v);if(!std::isfinite(n))throw std::invalid_argument("nonfinite");return n;}
 int integer(int lo=0,int hi=1000000)const{double n=num();if(n<lo||n>hi||std::floor(n)!=n)throw std::invalid_argument("integer out of range");return int(n);}
 bool boolean()const{return std::get<bool>(v);} const Array& array()const{return std::get<Array>(v);}
 static Json from(yyjson_val* p,int depth=0){
  if(depth>32)throw std::invalid_argument("JSON too deep");
  if(yyjson_is_null(p))return {};if(yyjson_is_bool(p))return Json(yyjson_get_bool(p));if(yyjson_is_num(p))return Json(yyjson_get_num(p));if(yyjson_is_str(p))return Json(std::string(yyjson_get_str(p),yyjson_get_len(p)));
  if(yyjson_is_arr(p)){Array a;size_t i,n;yyjson_val*x;yyjson_arr_foreach(p,i,n,x)a.push_back(from(x,depth+1));return a;}
  if(yyjson_is_obj(p)){Object a;size_t i,n;yyjson_val*k,*x;yyjson_obj_foreach(p,i,n,k,x){auto key=std::string(yyjson_get_str(k),yyjson_get_len(k));if(a.count(key))throw std::invalid_argument("duplicate key");a.emplace(key,from(x,depth+1));}return a;}
  throw std::invalid_argument("invalid JSON");
 }
 static Json parse(const std::string& s){auto*d=yyjson_read(s.data(),s.size(),0);if(!d)throw std::invalid_argument("invalid JSON");try{auto j=from(yyjson_doc_get_root(d));yyjson_doc_free(d);return j;}catch(...){yyjson_doc_free(d);throw;}}
 yyjson_mut_val* to(yyjson_mut_doc*d)const{
  if(std::holds_alternative<std::nullptr_t>(v))return yyjson_mut_null(d);
  if(auto p=std::get_if<bool>(&v))return yyjson_mut_bool(d,*p);
  if(auto p=std::get_if<double>(&v)){if(std::isfinite(*p)&&std::floor(*p)==*p&&std::abs(*p)<9007199254740992.)return yyjson_mut_sint(d,static_cast<int64_t>(*p));return yyjson_mut_real(d,*p);}
  if(auto p=std::get_if<std::string>(&v))return yyjson_mut_strncpy(d,p->data(),p->size());
  if(auto p=std::get_if<Array>(&v)){auto*a=yyjson_mut_arr(d);for(auto&x:*p)yyjson_mut_arr_append(a,x.to(d));return a;}
  auto*o=yyjson_mut_obj(d);for(auto&[k,x]:std::get<Object>(v))yyjson_mut_obj_add(o,yyjson_mut_strcpy(d,k.c_str()),x.to(d));return o;
 }
 std::string dump()const{auto*d=yyjson_mut_doc_new(nullptr);yyjson_mut_doc_set_root(d,to(d));size_t n;char*s=yyjson_mut_write(d,0,&n);if(!s){yyjson_mut_doc_free(d);throw std::runtime_error("JSON write");}std::string out(s,n);free(s);yyjson_mut_doc_free(d);return out;}
};
inline Json obj(std::initializer_list<std::pair<const std::string,Json>> x){return Json::Object(x);}
}
