package main

import (
	"fmt"
	"net/http"
)

type Server struct {
	addr string
}

type Handler interface {
	Serve(w http.ResponseWriter) error
}

func NewServer(addr string) *Server {
	return &Server{addr: addr}
}

func (s *Server) Start() error {
	msg := `multi
line { raw`
	fmt.Println(msg)
	return nil
}

func (s Server) Addr() string { return s.addr }

func (c *Cache[K, V]) Get(key K) V {
	return c.items[key]
}

func (Server) Name() string {
	return "s"
}
